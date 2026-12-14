#include "core/tabs/TabManager.h"

#include "core/tabs/BrowserTab.h"
#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"
#include "engines/api/IBrowserPage.h"
#include "engines/engine-manager/EngineManager.h"
#include "services/bookmarks/BookmarkService.h"
#include "services/history/HistoryService.h"

#include <QQuickItem>

namespace Kestrel {

TabManager::TabManager(EngineManager *engines, HistoryService *history,
                       BookmarkService *bookmarks, QObject *parent)
    : QAbstractListModel(parent)
    , m_engines(engines)
    , m_history(history)
    , m_bookmarks(bookmarks)
{
    if (m_bookmarks) {
        connect(m_bookmarks, &BookmarkService::changed,
                this, &TabManager::updateAllBookmarks);
    }
}

TabManager::~TabManager()
{
    m_shuttingDown = true;
    for (BrowserTab *tab : m_tabs) {
        tab->disconnect(this);
        tab->deleteLater();
    }
    m_tabs.clear();
}

int TabManager::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_tabs.size());
}

QVariant TabManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tabs.size())
        return {};
    BrowserTab *tab = m_tabs.at(index.row());
    switch (role) {
    case TabRole:
        return QVariant::fromValue(tab);
    case IdRole:
        return tab->id();
    case TitleRole:
        return tab->title();
    case UrlRole:
        return tab->url();
    case IconUrlRole:
        return tab->iconUrl();
    case LoadingRole:
        return tab->loading();
    case ProgressRole:
        return tab->loadProgress();
    case ActiveRole:
        return index.row() == m_activeIndex;
    case AudibleRole:
        return tab->audible();
    case MutedRole:
        return tab->muted();
    case CrashedRole:
        return tab->crashed();
    case IsNewTabRole:
        return tab->isNewTab();
    default:
        return {};
    }
}

QHash<int, QByteArray> TabManager::roleNames() const
{
    return {
        {TabRole, "tab"},
        {IdRole, "tabId"},
        {TitleRole, "title"},
        {UrlRole, "url"},
        {IconUrlRole, "iconUrl"},
        {LoadingRole, "loading"},
        {ProgressRole, "progress"},
        {ActiveRole, "active"},
        {AudibleRole, "audible"},
        {MutedRole, "muted"},
        {CrashedRole, "crashed"},
        {IsNewTabRole, "isNewTab"},
    };
}

BrowserTab *TabManager::activeTab() const
{
    if (m_activeIndex < 0 || m_activeIndex >= m_tabs.size())
        return nullptr;
    return m_tabs.at(m_activeIndex);
}

BrowserTab *TabManager::createTab(const QUrl &url, bool background)
{
    if (!m_engines) {
        emit errorOccurred(QStringLiteral("No engine manager"));
        return nullptr;
    }
    IBrowserPage *page = m_engines->createPage();
    if (!page) {
        emit errorOccurred(QStringLiteral("The active engine could not create a page"));
        return nullptr;
    }

    auto *tab = new BrowserTab(page, this);
    connectTab(tab);

    const int row = static_cast<int>(m_tabs.size());
    beginInsertRows({}, row, row);
    m_tabs.append(tab);
    endInsertRows();
    emit countChanged();
    emit tabCreated(tab);

    if (!background || m_activeIndex < 0)
        setActiveIndex(row);

    if (!url.isEmpty() && url.scheme() != QStringLiteral("kestrel"))
        tab->navigate(url);
    return tab;
}

BrowserTab *TabManager::newTab()
{
    return createTab({}, false);
}

BrowserTab *TabManager::newTabWithUrl(const QUrl &url)
{
    return createTab(url, false);
}

void TabManager::connectTab(BrowserTab *tab)
{
    auto notify = [this, tab]() { notifyRow(tab); };

    connect(tab, &BrowserTab::titleChanged, this, notify);
    connect(tab, &BrowserTab::urlChanged, this, [this, tab]() {
        updateBookmark(tab);
        notifyRow(tab);
    });
    connect(tab, &BrowserTab::iconUrlChanged, this, notify);
    connect(tab, &BrowserTab::loadingChanged, this, notify);
    connect(tab, &BrowserTab::loadProgressChanged, this, notify);
    connect(tab, &BrowserTab::canGoBackChanged, this, notify);
    connect(tab, &BrowserTab::canGoForwardChanged, this, notify);
    connect(tab, &BrowserTab::isNewTabChanged, this, notify);
    connect(tab, &BrowserTab::isBookmarkedChanged, this, notify);
    connect(tab, &BrowserTab::audioChanged, this, notify);
    connect(tab, &BrowserTab::crashedChanged, this, notify);

    connect(tab, &BrowserTab::loadFinished, this,
            [this, tab](bool ok, const QUrl &url, const QString &title) {
                if (ok && !url.isEmpty() && m_history)
                    m_history->addVisit(url, title);
                updateBookmark(tab);
                notifyRow(tab);
            });

    if (tab->enginePage()) {
        IBrowserPage *page = tab->enginePage();
        connect(page, &IBrowserPage::downloadRequested,
                this, &TabManager::downloadRequested);
        connect(page, &IBrowserPage::permissionRequested,
                this, &TabManager::permissionRequested);
        connect(page, &IBrowserPage::contextMenuRequested,
                this, &TabManager::contextMenuRequested);
        connect(page, &IBrowserPage::fullScreenChanged,
                this, &TabManager::fullScreenChanged);
        connect(page, &IBrowserPage::linkHovered,
                this, &TabManager::linkHovered);
        connect(page, &IBrowserPage::newWindowRequested, this,
                [this, tab](QObject *request, const QUrl &url, bool background) {
                    adoptNewWindow(tab, request, url, background);
                });
    }
}

void TabManager::adoptNewWindow(BrowserTab *source, QObject *request,
                                const QUrl &url, bool background)
{
    Q_UNUSED(source);
    if (!request) {
        emit errorOccurred(QStringLiteral("Engine supplied an invalid new-window request"));
        return;
    }
    BrowserTab *target = createTab({}, true);
    if (!target || !target->enginePage()) {
        emit errorOccurred(QStringLiteral("Could not create a tab for the link"));
        return;
    }
    if (!target->enginePage()->acceptWindowRequest(request)) {
        const int index = rowForTab(target);
        if (index >= 0)
            closeTab(index);
        emit errorOccurred(QStringLiteral("The active engine could not open the link"));
        return;
    }
    if (!background) {
        const int index = rowForTab(target);
        if (index >= 0)
            setActiveIndex(index);
    }
    Q_UNUSED(url);
}

void TabManager::closeTab(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    BrowserTab *tab = m_tabs.at(index);
    const QString id = tab->id();
    const bool wasActive = index == m_activeIndex;

    if (wasActive)
        tab->stop();

    beginRemoveRows({}, index, index);
    m_tabs.removeAt(index);
    endRemoveRows();

    tab->disconnect(this);
    emit tabClosed(id);
    emit countChanged();

    if (m_tabs.isEmpty()) {
        m_activeIndex = -1;
        emit activeIndexChanged();
        emit activeTabChanged();
        if (!m_shuttingDown)
            createTab();
    } else if (wasActive) {
        const int newIndex = qMin(index, static_cast<int>(m_tabs.size()) - 1);
        m_activeIndex = -1;
        setActiveIndex(newIndex);
    } else {
        if (index < m_activeIndex)
            --m_activeIndex;
        emit activeIndexChanged();
        notifyActiveRows();
    }

    tab->deleteLater();
}

void TabManager::closeActiveTab()
{
    closeTab(m_activeIndex);
}

void TabManager::activate(int index)
{
    setActiveIndex(index);
}

void TabManager::setActiveIndex(int index)
{
    if (index < 0 || index >= m_tabs.size() || index == m_activeIndex)
        return;
    m_activeIndex = index;
    emit activeIndexChanged();
    emit activeTabChanged();
    notifyActiveRows();
    BrowserTab *tab = activeTab();
    if (tab && tab->enginePage())
        tab->enginePage()->focusView();
}

void TabManager::notifyRow(const BrowserTab *tab)
{
    const int row = rowForTab(tab);
    if (row < 0)
        return;
    emit dataChanged(index(row), index(row));
}

void TabManager::notifyActiveRows()
{
    if (m_tabs.isEmpty())
        return;
    emit dataChanged(index(0), index(static_cast<int>(m_tabs.size()) - 1),
                     {ActiveRole});
}

int TabManager::rowForTab(const BrowserTab *tab) const
{
    for (int i = 0; i < m_tabs.size(); ++i) {
        if (m_tabs.at(i) == tab)
            return i;
    }
    return -1;
}

void TabManager::updateBookmark(BrowserTab *tab)
{
    if (!tab || !m_bookmarks)
        return;
    tab->setBookmarked(!tab->url().isEmpty() && m_bookmarks->isBookmarked(tab->url()));
}

void TabManager::updateAllBookmarks()
{
    for (BrowserTab *tab : m_tabs)
        updateBookmark(tab);
}

void TabManager::moveTab(int from, int to)
{
    if (from < 0 || from >= m_tabs.size() || to < 0 || to >= m_tabs.size()
        || from == to) {
        return;
    }
    BrowserTab *active = activeTab();
    const int destination = to > from ? to + 1 : to;
    beginMoveRows({}, from, from, {}, destination);
    m_tabs.move(from, to);
    endMoveRows();

    m_activeIndex = rowForTab(active);
    emit activeIndexChanged();
    emit activeTabChanged();
    notifyActiveRows();
}

void TabManager::closeOtherTabs(int keepIndex)
{
    if (keepIndex < 0 || keepIndex >= m_tabs.size())
        return;
    BrowserTab *keep = m_tabs.at(keepIndex);
    for (int i = static_cast<int>(m_tabs.size()) - 1; i >= 0; --i) {
        if (m_tabs.at(i) != keep)
            closeTab(i);
    }
    setActiveIndex(rowForTab(keep));
}

void TabManager::closeTabsToRight(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;
    for (int i = static_cast<int>(m_tabs.size()) - 1; i > index; --i)
        closeTab(i);
}

BrowserTab *TabManager::get(int index) const
{
    if (index < 0 || index >= m_tabs.size())
        return nullptr;
    return m_tabs.at(index);
}

int TabManager::indexOfId(const QString &id) const
{
    for (int i = 0; i < m_tabs.size(); ++i) {
        if (m_tabs.at(i)->id() == id)
            return i;
    }
    return -1;
}

void TabManager::nextTab()
{
    if (m_tabs.size() < 2)
        return;
    setActiveIndex((m_activeIndex + 1) % m_tabs.size());
}

void TabManager::previousTab()
{
    if (m_tabs.size() < 2)
        return;
    setActiveIndex((m_activeIndex - 1 + m_tabs.size()) % m_tabs.size());
}

QVector<SessionTab> TabManager::sessionTabs() const
{
    QVector<SessionTab> result;
    for (int i = 0; i < m_tabs.size(); ++i) {
        BrowserTab *tab = m_tabs.at(i);
        SessionTab state;
        state.url = tab->url();
        state.title = tab->title();
        state.active = i == m_activeIndex;
        result.append(state);
    }
    return result;
}

void TabManager::restoreSession(const QVector<SessionTab> &tabs)
{
    int activeRow = -1;
    for (const SessionTab &state : tabs) {
        if (!state.url.isValid() || state.url.isEmpty())
            continue;
        BrowserTab *tab = createTab(state.url, true);
        if (!tab)
            continue;
        if (state.active)
            activeRow = rowForTab(tab);
    }
    if (m_tabs.isEmpty())
        createTab();
    else if (activeRow >= 0)
        setActiveIndex(activeRow);
    else
        setActiveIndex(0);
}

void TabManager::shutdown()
{
    m_shuttingDown = true;
}

} // namespace Kestrel
