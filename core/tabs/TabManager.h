#pragma once

#include "core/sessions/SessionService.h"
#include "core/tabs/BrowserTab.h"
#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"

#include <QAbstractListModel>
#include <QUrl>
#include <QVector>

namespace Kestrel {

class BookmarkService;
class BrowserTab;
class EngineManager;
class HistoryService;

/**
 * Tab lifecycle and the QML list model. Pages are created through EngineManager;
 * the tab manager never references a concrete engine.
 */
class TabManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeIndexChanged)
    Q_PROPERTY(BrowserTab *activeTab READ activeTab NOTIFY activeTabChanged)

public:
    enum Roles {
        TabRole = Qt::UserRole + 1,
        IdRole,
        TitleRole,
        UrlRole,
        IconUrlRole,
        LoadingRole,
        ProgressRole,
        ActiveRole,
        AudibleRole,
        MutedRole,
        CrashedRole,
        IsNewTabRole,
    };
    Q_ENUM(Roles)

    TabManager(EngineManager *engines, HistoryService *history,
               BookmarkService *bookmarks, QObject *parent = nullptr);
    ~TabManager() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_tabs.size()); }
    int activeIndex() const { return m_activeIndex; }
    BrowserTab *activeTab() const;

    BrowserTab *createTab(const QUrl &url = {}, bool background = false);
    Q_INVOKABLE Kestrel::BrowserTab *newTab();
    Q_INVOKABLE Kestrel::BrowserTab *newTabWithUrl(const QUrl &url);
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void closeActiveTab();
    Q_INVOKABLE void activate(int index);
    Q_INVOKABLE void moveTab(int from, int to);
    Q_INVOKABLE void closeOtherTabs(int keepIndex);
    Q_INVOKABLE void closeTabsToRight(int index);
    Q_INVOKABLE Kestrel::BrowserTab *get(int index) const;
    Q_INVOKABLE int indexOfId(const QString &id) const;
    Q_INVOKABLE void nextTab();
    Q_INVOKABLE void previousTab();

    QVector<SessionTab> sessionTabs() const;
    void restoreSession(const QVector<SessionTab> &tabs);
    void shutdown();

signals:
    void countChanged();
    void activeIndexChanged();
    void activeTabChanged();
    void tabCreated(Kestrel::BrowserTab *tab);
    void tabClosed(const QString &id);
    void errorOccurred(const QString &message);

    void downloadRequested(Kestrel::EngineDownloadRequest *request);
    void permissionRequested(Kestrel::EnginePermissionRequest *request);
    void contextMenuRequested(QObject *request);
    void fullScreenChanged(bool fullScreen);
    void linkHovered(const QUrl &url);

private:
    void connectTab(BrowserTab *tab);
    void setActiveIndex(int index);
    int rowForTab(const BrowserTab *tab) const;
    void notifyRow(const BrowserTab *tab);
    void notifyActiveRows();
    void updateBookmark(BrowserTab *tab);
    void updateAllBookmarks();
    void adoptNewWindow(BrowserTab *source, QObject *request, const QUrl &url,
                        bool background);

    EngineManager *m_engines = nullptr;
    HistoryService *m_history = nullptr;
    BookmarkService *m_bookmarks = nullptr;
    QVector<BrowserTab *> m_tabs;
    int m_activeIndex = -1;
    bool m_shuttingDown = false;
};

} // namespace Kestrel
