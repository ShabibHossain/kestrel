#include "app/BrowserController.h"

#include "core/permissions/PermissionManager.h"
#include "core/sessions/SessionService.h"
#include "core/tabs/BrowserTab.h"
#include "core/tabs/TabManager.h"
#include "engines/api/IBrowserPage.h"
#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"
#include "engines/engine-manager/EngineManager.h"
#include "services/bookmarks/BookmarkService.h"
#include "services/downloads/DownloadService.h"
#include "services/history/HistoryService.h"
#include "services/search/SearchService.h"
#include "services/settings/SettingsService.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QTimer>
#include <QUrl>

namespace Kestrel {

BrowserController::BrowserController(EngineManager *engines, TabManager *tabs,
                                     BookmarkService *bookmarks,
                                     HistoryService *history,
                                     DownloadService *downloads,
                                     PermissionManager *permissions,
                                     SettingsService *settings,
                                     SearchService *search,
                                     SessionService *sessions, QObject *parent)
    : QObject(parent)
    , m_engines(engines)
    , m_tabs(tabs)
    , m_bookmarks(bookmarks)
    , m_history(history)
    , m_downloads(downloads)
    , m_permissions(permissions)
    , m_settings(settings)
    , m_search(search)
    , m_sessions(sessions)
{
    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    m_toastTimer->setInterval(3200);
    connect(m_toastTimer, &QTimer::timeout, this, [this]() {
        m_toast.clear();
        emit toastChanged();
    });

    wireTabs();
}

BrowserController::~BrowserController()
{
    clearPendingPermission();
}

void BrowserController::wireTabs()
{
    if (!m_tabs)
        return;

    connect(m_tabs, &TabManager::activeTabChanged, this, [this]() {
        wireActiveTab(m_tabs ? m_tabs->activeTab() : nullptr);
        emit activeTabChanged();
        emitActiveState();
        updateAddressText();
    });
    connect(m_tabs, &TabManager::activeIndexChanged, this,
            &BrowserController::activeTabChanged);
    connect(m_tabs, &TabManager::downloadRequested, this,
            &BrowserController::handleDownloadRequest);
    connect(m_tabs, &TabManager::permissionRequested, this,
            &BrowserController::handlePermissionRequest);
    connect(m_tabs, &TabManager::contextMenuRequested, this,
            &BrowserController::handleContextMenu);
    connect(m_tabs, &TabManager::fullScreenChanged, this, [this](bool full) {
        if (m_fullScreen == full)
            return;
        m_fullScreen = full;
        emit fullScreenChanged();
    });
    connect(m_tabs, &TabManager::linkHovered, this, [this](const QUrl &url) {
        updateStatus(url.isEmpty() ? QString() : url.toString());
    });
    connect(m_tabs, &TabManager::errorOccurred, this,
            &BrowserController::errorOccurred);

    wireActiveTab(m_tabs->activeTab());
}

void BrowserController::wireActiveTab(BrowserTab *tab)
{
    if (m_connectedTab == tab)
        return;
    if (m_connectedTab)
        m_connectedTab->disconnect(this);
    m_connectedTab = tab;
    if (!tab)
        return;

    connect(tab, &BrowserTab::titleChanged, this,
            &BrowserController::pageTitleChanged);
    connect(tab, &BrowserTab::urlChanged, this, [this]() {
        updateAddressText();
        emit pageUrlChanged();
    });
    connect(tab, &BrowserTab::loadingChanged, this,
            &BrowserController::loadingChanged);
    connect(tab, &BrowserTab::loadProgressChanged, this,
            &BrowserController::loadProgressChanged);
    connect(tab, &BrowserTab::canGoBackChanged, this,
            &BrowserController::canGoBackChanged);
    connect(tab, &BrowserTab::canGoForwardChanged, this,
            &BrowserController::canGoForwardChanged);
    connect(tab, &BrowserTab::isBookmarkedChanged, this,
            &BrowserController::bookmarkedChanged);
    connect(tab, &BrowserTab::zoomFactorChanged, this,
            &BrowserController::zoomPercentChanged);
    connect(tab, &BrowserTab::navigationStarted, this,
            [this]() { updateStatus(QString()); });
    connect(tab, &BrowserTab::loadFinished, this,
            [this](bool ok, const QUrl &url, const QString &title) {
                Q_UNUSED(url);
                Q_UNUSED(title);
                updateStatus(QString());
                if (!ok)
                    showToast(QStringLiteral("The page could not be loaded"));
                emitActiveState();
            });
}

void BrowserController::emitActiveState()
{
    emit pageTitleChanged();
    emit pageUrlChanged();
    emit loadingChanged();
    emit loadProgressChanged();
    emit canGoBackChanged();
    emit canGoForwardChanged();
    emit bookmarkedChanged();
    emit zoomPercentChanged();
    emit addressTextChanged();
}

BrowserTab *BrowserController::activeTab() const
{
    return m_tabs ? m_tabs->activeTab() : nullptr;
}

QString BrowserController::addressText() const
{
    BrowserTab *tab = activeTab();
    if (!tab || tab->isNewTab())
        return {};
    return tab->url().toString();
}

QString BrowserController::pageTitle() const
{
    BrowserTab *tab = activeTab();
    return tab ? tab->title() : QString();
}

QUrl BrowserController::pageUrl() const
{
    BrowserTab *tab = activeTab();
    return tab ? tab->url() : QUrl();
}

bool BrowserController::loading() const
{
    BrowserTab *tab = activeTab();
    return tab && tab->loading();
}

int BrowserController::loadProgress() const
{
    BrowserTab *tab = activeTab();
    return tab ? tab->loadProgress() : 0;
}

bool BrowserController::canGoBack() const
{
    BrowserTab *tab = activeTab();
    return tab && tab->canGoBack();
}

bool BrowserController::canGoForward() const
{
    BrowserTab *tab = activeTab();
    return tab && tab->canGoForward();
}

bool BrowserController::bookmarked() const
{
    BrowserTab *tab = activeTab();
    return tab && tab->isBookmarked();
}

QString BrowserController::securityLabel() const
{
    BrowserTab *tab = activeTab();
    if (!tab || tab->isNewTab())
        return {};
    const QUrl url = tab->url();
    if (url.scheme() == QStringLiteral("https"))
        return QStringLiteral("Secure connection");
    if (url.scheme() == QStringLiteral("http"))
        return QStringLiteral("Not secure");
    if (url.scheme() == QStringLiteral("file"))
        return QStringLiteral("Local file");
    return QStringLiteral("Internal page");
}

int BrowserController::zoomPercent() const
{
    BrowserTab *tab = activeTab();
    return qRound((tab ? tab->zoomFactor() : 1.0) * 100.0);
}

QString BrowserController::engineName() const
{
    if (!m_engines)
        return QStringLiteral("Unavailable");
    IBrowserEngine *engine = m_engines->activeEngine();
    return engine ? engine->displayName() : QStringLiteral("Unavailable");
}

QVariantMap BrowserController::engineCapabilities() const
{
    return m_engines ? m_engines->activeCapabilities() : QVariantMap();
}

QString BrowserController::applicationVersion() const
{
    return QCoreApplication::applicationVersion();
}

void BrowserController::setStartupError(const QString &message)
{
    if (m_startupError == message)
        return;
    m_startupError = message;
    emit startupErrorChanged();
}

void BrowserController::updateAddressText()
{
    const QString text = addressText();
    if (m_addressText == text)
        return;
    m_addressText = text;
    emit addressTextChanged();
}

void BrowserController::updateStatus(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

void BrowserController::navigateFromAddress(const QString &input)
{
    BrowserTab *tab = activeTab();
    if (!tab || !m_search) {
        showToast(QStringLiteral("Search is unavailable"));
        return;
    }
    const ResolvedNavigation resolved = m_search->resolve(input);
    switch (resolved.kind) {
    case ResolvedNavigation::Kind::Invalid:
        showToast(resolved.error.isEmpty()
                      ? QStringLiteral("That address is not valid")
                      : resolved.error);
        return;
    case ResolvedNavigation::Kind::InternalNewTab:
        tab->resetToNewTab();
        emit focusAddressRequested();
        return;
    case ResolvedNavigation::Kind::Search:
    case ResolvedNavigation::Kind::Url:
        closeTransientSurfaces();
        tab->navigate(resolved.url);
        return;
    }
}

void BrowserController::navigateTo(const QString &url)
{
    BrowserTab *tab = activeTab();
    if (!tab)
        return;
    const QString trimmed = url.trimmed();
    if (trimmed.isEmpty())
        return;
    if (trimmed == QStringLiteral("kestrel://newtab")) {
        tab->resetToNewTab();
        return;
    }
    QUrl target(trimmed, QUrl::TolerantMode);
    if (!target.isValid()) {
        showToast(QStringLiteral("That address is not valid"));
        return;
    }
    closeTransientSurfaces();
    tab->navigate(target);
}

void BrowserController::goBack()
{
    if (BrowserTab *tab = activeTab())
        tab->goBack();
}

void BrowserController::goForward()
{
    if (BrowserTab *tab = activeTab())
        tab->goForward();
}

void BrowserController::reloadOrStop()
{
    BrowserTab *tab = activeTab();
    if (!tab)
        return;
    if (tab->loading())
        tab->stop();
    else
        tab->reload();
}

void BrowserController::stop()
{
    if (BrowserTab *tab = activeTab())
        tab->stop();
}

void BrowserController::reload()
{
    if (BrowserTab *tab = activeTab())
        tab->reload();
}

void BrowserController::home()
{
    BrowserTab *tab = activeTab();
    if (!tab)
        return;
    const QString homepage = m_settings
        ? m_settings->value(QStringLiteral("homepage")).toString().trimmed()
        : QString();
    if (!homepage.isEmpty()) {
        QUrl target(homepage, QUrl::TolerantMode);
        if (target.isValid())
            tab->navigate(target);
    } else {
        tab->resetToNewTab();
    }
}

void BrowserController::retry()
{
    if (BrowserTab *tab = activeTab())
        tab->reload();
}

void BrowserController::focusAddress()
{
    if (m_fullScreen) {
        m_fullScreen = false;
        emit fullScreenChanged();
    }
    emit focusAddressRequested();
}

void BrowserController::focusContent()
{
    BrowserTab *tab = activeTab();
    if (tab && tab->enginePage())
        tab->enginePage()->focusView();
}

void BrowserController::newTab()
{
    if (!m_tabs)
        return;
    closeTransientSurfaces();
    if (!m_tabs->newTab())
        return;
    const bool focusAddress = m_settings
        ? m_settings->value(QStringLiteral("newTabFocusAddressBar")).toBool()
        : true;
    if (focusAddress)
        emit focusAddressRequested();
}

void BrowserController::closeTab(int index)
{
    if (!m_tabs)
        return;
    if (BrowserTab *tab = m_tabs->get(index)) {
        if (!tab->isNewTab() && !tab->url().isEmpty()) {
            m_closedTabUrls.append(tab->url().toString());
            if (m_closedTabUrls.size() > 20)
                m_closedTabUrls.removeFirst();
        }
    }
    m_tabs->closeTab(index);
}

void BrowserController::closeActiveTab()
{
    if (!m_tabs)
        return;
    closeTab(m_tabs->activeIndex());
}

void BrowserController::activateTab(int index)
{
    if (m_tabs)
        m_tabs->activate(index);
}

void BrowserController::moveTab(int from, int to)
{
    if (m_tabs)
        m_tabs->moveTab(from, to);
}

void BrowserController::nextTab()
{
    if (m_tabs)
        m_tabs->nextTab();
}

void BrowserController::previousTab()
{
    if (m_tabs)
        m_tabs->previousTab();
}

void BrowserController::reopenClosedTab()
{
    if (m_closedTabUrls.isEmpty()) {
        showToast(QStringLiteral("No recently closed tabs"));
        return;
    }
    const QString url = m_closedTabUrls.takeLast();
    if (m_tabs) {
        BrowserTab *tab = m_tabs->newTabWithUrl(QUrl(url));
        Q_UNUSED(tab);
    }
}

void BrowserController::toggleBookmark()
{
    BrowserTab *tab = activeTab();
    if (!tab || !m_bookmarks || tab->isNewTab() || tab->url().isEmpty()) {
        showToast(QStringLiteral("Open a page before bookmarking"));
        return;
    }
    const bool wasBookmarked = m_bookmarks->isBookmarked(tab->url());
    if (!m_bookmarks->toggle(tab->url(), tab->title())) {
        showToast(QStringLiteral("Could not update the bookmark"));
        return;
    }
    showToast(wasBookmarked ? QStringLiteral("Bookmark removed")
                            : QStringLiteral("Bookmark added"));
}

void BrowserController::zoomIn()
{
    if (BrowserTab *tab = activeTab())
        tab->setZoomFactor(qMin(5.0, tab->zoomFactor() * 1.1));
}

void BrowserController::zoomOut()
{
    if (BrowserTab *tab = activeTab())
        tab->setZoomFactor(qMax(0.25, tab->zoomFactor() / 1.1));
}

void BrowserController::resetZoom()
{
    if (BrowserTab *tab = activeTab())
        tab->setZoomFactor(1.0);
}

void BrowserController::toggleFullScreen()
{
    m_fullScreen = !m_fullScreen;
    emit fullScreenChanged();
}

void BrowserController::closeTransientSurfaces()
{
    bool changed = false;
    if (m_libraryOpen) {
        m_libraryOpen = false;
        emit libraryOpenChanged();
        changed = true;
    }
    if (m_menuOpen) {
        m_menuOpen = false;
        emit menuOpenChanged();
        changed = true;
    }
    if (m_downloadsOpen) {
        m_downloadsOpen = false;
        emit downloadsOpenChanged();
        changed = true;
    }
    if (m_aboutOpen) {
        m_aboutOpen = false;
        emit aboutOpenChanged();
        changed = true;
    }
    Q_UNUSED(changed);
    hideContextMenu();
}

void BrowserController::toggleLibrary()
{
    const bool open = !m_libraryOpen;
    closeTransientSurfaces();
    m_libraryOpen = open;
    emit libraryOpenChanged();
}

void BrowserController::closeLibrary()
{
    if (!m_libraryOpen)
        return;
    m_libraryOpen = false;
    emit libraryOpenChanged();
}

void BrowserController::openMenu()
{
    const bool open = !m_menuOpen;
    closeTransientSurfaces();
    m_menuOpen = open;
    emit menuOpenChanged();
}

void BrowserController::closeMenu()
{
    if (!m_menuOpen)
        return;
    m_menuOpen = false;
    emit menuOpenChanged();
}

void BrowserController::openSettings()
{
    openSettingsPage(0);
}

void BrowserController::openSettingsPage(int page)
{
    closeTransientSurfaces();
    const int bounded = qBound(0, page, 4);
    if (m_settingsPage != bounded) {
        m_settingsPage = bounded;
        emit settingsPageChanged();
    }
    m_settingsOpen = true;
    emit settingsOpenChanged();
}

void BrowserController::closeSettings()
{
    if (!m_settingsOpen)
        return;
    m_settingsOpen = false;
    emit settingsOpenChanged();
}

void BrowserController::openDownloads()
{
    closeTransientSurfaces();
    m_downloadsOpen = true;
    emit downloadsOpenChanged();
}

void BrowserController::closeDownloads()
{
    if (!m_downloadsOpen)
        return;
    m_downloadsOpen = false;
    emit downloadsOpenChanged();
}

void BrowserController::openAbout()
{
    closeTransientSurfaces();
    m_aboutOpen = true;
    emit aboutOpenChanged();
}

void BrowserController::closeAbout()
{
    if (!m_aboutOpen)
        return;
    m_aboutOpen = false;
    emit aboutOpenChanged();
}

void BrowserController::handleDownloadRequest(EngineDownloadRequest *request)
{
    if (!request) {
        showToast(QStringLiteral("The download request was invalid"));
        return;
    }
    if (!m_downloads) {
        request->cancel();
        request->deleteLater();
        showToast(QStringLiteral("Downloads are unavailable"));
        return;
    }
    m_downloads->handleDownload(request);
}

void BrowserController::cancelDownload(int row)
{
    if (m_downloads)
        m_downloads->cancel(row);
}

void BrowserController::removeDownload(int row)
{
    if (m_downloads)
        m_downloads->remove(row);
}

void BrowserController::clearDownloads()
{
    if (m_downloads)
        m_downloads->clearCompleted();
}

void BrowserController::handlePermissionRequest(EnginePermissionRequest *request)
{
    if (!request) {
        showToast(QStringLiteral("The permission request was invalid"));
        return;
    }

    const QUrl origin = request->origin();
    const QString type = request->permissionType();
    if (m_permissions && request->persistentAllowed()) {
        const PermissionManager::Decision decision = m_permissions->decision(origin, type);
        if (decision == PermissionManager::Granted) {
            request->grant(true);
            request->deleteLater();
            return;
        }
        if (decision == PermissionManager::Denied) {
            request->deny();
            request->deleteLater();
            return;
        }
    }

    clearPendingPermission();
    m_permissionRequest = request;
    m_pendingPermission = {
        {QStringLiteral("origin"), PermissionManager::normalizedOrigin(origin)},
        {QStringLiteral("host"), origin.host()},
        {QStringLiteral("type"), type},
        {QStringLiteral("displayName"), request->displayName()},
        {QStringLiteral("persistent"), request->persistentAllowed()},
    };
    emit pendingPermissionChanged();

    connect(request, &EnginePermissionRequest::resolved, this,
            [this, request]() {
                if (m_permissionRequest == request)
                    clearPendingPermission();
            });
}

void BrowserController::clearPendingPermission()
{
    if (m_permissionRequest) {
        m_permissionRequest->disconnect(this);
        // An unanswered prompt fails closed when it is discarded.
        m_permissionRequest->deny();
        m_permissionRequest->deleteLater();
        m_permissionRequest = nullptr;
    }
    if (!m_pendingPermission.isEmpty()) {
        m_pendingPermission.clear();
        emit pendingPermissionChanged();
    }
}

void BrowserController::resolvePermission(bool allow, bool remember)
{
    if (!m_permissionRequest) {
        dismissPermission();
        return;
    }
    EnginePermissionRequest *request = m_permissionRequest;
    m_permissionRequest = nullptr;

    if (allow)
        request->grant(remember);
    else
        request->deny();

    if (remember && m_permissions && request->persistentAllowed()) {
        m_permissions->setDecision(request->origin(), request->permissionType(),
                                   allow ? PermissionManager::Granted
                                         : PermissionManager::Denied);
    }

    request->disconnect(this);
    request->deleteLater();
    m_pendingPermission.clear();
    emit pendingPermissionChanged();
    showToast(allow ? QStringLiteral("Permission allowed")
                    : QStringLiteral("Permission blocked"));
}

void BrowserController::dismissPermission()
{
    clearPendingPermission();
}

void BrowserController::handleContextMenu(QObject *request)
{
    hideContextMenu();
    if (!request)
        return;

    const QUrl linkUrl = request->property("linkUrl").toUrl();
    const QString linkText = request->property("linkText").toString();
    const QString selectedText = request->property("selectedText").toString();
    const QUrl mediaUrl = request->property("mediaUrl").toUrl();
    const bool editable = request->property("isContentEditable").toBool();
    const QPointF position = request->property("position").toPointF();

    m_contextMenu = {
        {QStringLiteral("linkUrl"), linkUrl.toString()},
        {QStringLiteral("linkText"), linkText},
        {QStringLiteral("selection"), selectedText},
        {QStringLiteral("mediaUrl"), mediaUrl.toString()},
        {QStringLiteral("editable"), editable},
        {QStringLiteral("hasLink"), !linkUrl.isEmpty()},
        {QStringLiteral("hasSelection"), !selectedText.isEmpty()},
        {QStringLiteral("x"), position.x()},
        {QStringLiteral("y"), position.y()},
    };
    m_contextMenuVisible = true;
    emit contextMenuChanged();
}

void BrowserController::hideContextMenu()
{
    if (!m_contextMenuVisible && m_contextMenu.isEmpty())
        return;
    m_contextMenuVisible = false;
    m_contextMenu.clear();
    emit contextMenuChanged();
}

void BrowserController::openContextLink()
{
    const QString url = m_contextMenu.value(QStringLiteral("linkUrl")).toString();
    hideContextMenu();
    if (url.isEmpty() || !m_tabs)
        return;
    m_tabs->newTabWithUrl(QUrl(url));
}

void BrowserController::copyContextLink()
{
    const QString url = m_contextMenu.value(QStringLiteral("linkUrl")).toString();
    hideContextMenu();
    if (!url.isEmpty())
        copyText(url);
}

void BrowserController::copySelection()
{
    const QString selection = m_contextMenu.value(QStringLiteral("selection")).toString();
    hideContextMenu();
    if (!selection.isEmpty())
        copyText(selection);
}

void BrowserController::copyText(const QString &text)
{
    if (text.isEmpty())
        return;
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
    showToast(QStringLiteral("Copied to clipboard"));
}

void BrowserController::showToast(const QString &message)
{
    if (message.isEmpty())
        return;
    m_toast = message;
    emit toastChanged();
    m_toastTimer->start();
}

void BrowserController::quit()
{
    QCoreApplication::quit();
}

bool BrowserController::saveSession(QString *errorMessage)
{
    if (!m_sessions || !m_tabs)
        return false;
    const bool restore = m_settings
        ? m_settings->value(QStringLiteral("restoreSession")).toBool()
        : true;
    if (!restore)
        return m_sessions->clear(errorMessage);
    return m_sessions->save(m_tabs->sessionTabs(), errorMessage);
}

void BrowserController::restoreSession()
{
    if (!m_tabs)
        return;
    const bool restore = m_settings
        ? m_settings->value(QStringLiteral("restoreSession")).toBool()
        : true;
    if (restore && m_sessions) {
        bool found = false;
        const QVector<SessionTab> tabs = m_sessions->restore(&found);
        if (found && !tabs.isEmpty()) {
            m_tabs->restoreSession(tabs);
            return;
        }
    }
    m_tabs->newTab();
}

} // namespace Kestrel
