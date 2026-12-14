#pragma once

#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class QTimer;

namespace Kestrel {

class BookmarkService;
class BrowserTab;
class DownloadService;
class EngineManager;
class HistoryService;
class LayoutManager;
class PermissionManager;
class SearchService;
class SessionService;
class SettingsService;
class TabManager;
class ThemeManager;

/**
 * QML-facing orchestration for the browser shell.
 *
 * The controller owns user-intent flows (address entry, permissions, context
 * menu, session persistence) and exposes only engine-neutral state. It never
 * references Qt WebEngine types.
 */
class BrowserController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Kestrel::BrowserTab *activeTab READ activeTab NOTIFY activeTabChanged)
    Q_PROPERTY(QString addressText READ addressText NOTIFY addressTextChanged)
    Q_PROPERTY(QString pageTitle READ pageTitle NOTIFY pageTitleChanged)
    Q_PROPERTY(QUrl pageUrl READ pageUrl NOTIFY pageUrlChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(int loadProgress READ loadProgress NOTIFY loadProgressChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY canGoBackChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY canGoForwardChanged)
    Q_PROPERTY(bool bookmarked READ bookmarked NOTIFY bookmarkedChanged)
    Q_PROPERTY(QString securityLabel READ securityLabel NOTIFY pageUrlChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString toast READ toast NOTIFY toastChanged)
    Q_PROPERTY(bool fullScreen READ fullScreen NOTIFY fullScreenChanged)
    Q_PROPERTY(int zoomPercent READ zoomPercent NOTIFY zoomPercentChanged)

    Q_PROPERTY(bool libraryOpen READ libraryOpen NOTIFY libraryOpenChanged)
    Q_PROPERTY(bool menuOpen READ menuOpen NOTIFY menuOpenChanged)
    Q_PROPERTY(bool settingsOpen READ settingsOpen NOTIFY settingsOpenChanged)
    Q_PROPERTY(int settingsPage READ settingsPage NOTIFY settingsPageChanged)
    Q_PROPERTY(bool downloadsOpen READ downloadsOpen NOTIFY downloadsOpenChanged)
    Q_PROPERTY(bool aboutOpen READ aboutOpen NOTIFY aboutOpenChanged)
    Q_PROPERTY(QVariantMap pendingPermission READ pendingPermission
                   NOTIFY pendingPermissionChanged)
    Q_PROPERTY(QVariantMap contextMenu READ contextMenu NOTIFY contextMenuChanged)
    Q_PROPERTY(bool contextMenuVisible READ contextMenuVisible
                   NOTIFY contextMenuChanged)

    Q_PROPERTY(QString engineName READ engineName CONSTANT)
    Q_PROPERTY(QVariantMap engineCapabilities READ engineCapabilities CONSTANT)
    Q_PROPERTY(QString startupError READ startupError NOTIFY startupErrorChanged)
    Q_PROPERTY(QString applicationVersion READ applicationVersion CONSTANT)

public:
    BrowserController(EngineManager *engines, TabManager *tabs,
                      BookmarkService *bookmarks, HistoryService *history,
                      DownloadService *downloads, PermissionManager *permissions,
                      SettingsService *settings, SearchService *search,
                      SessionService *sessions, QObject *parent = nullptr);
    ~BrowserController() override;

    BrowserTab *activeTab() const;
    QString addressText() const;
    QString pageTitle() const;
    QUrl pageUrl() const;
    bool loading() const;
    int loadProgress() const;
    bool canGoBack() const;
    bool canGoForward() const;
    bool bookmarked() const;
    QString securityLabel() const;
    QString statusText() const { return m_statusText; }
    QString toast() const { return m_toast; }
    bool fullScreen() const { return m_fullScreen; }
    int zoomPercent() const;

    bool libraryOpen() const { return m_libraryOpen; }
    bool menuOpen() const { return m_menuOpen; }
    bool settingsOpen() const { return m_settingsOpen; }
    int settingsPage() const { return m_settingsPage; }
    bool downloadsOpen() const { return m_downloadsOpen; }
    bool aboutOpen() const { return m_aboutOpen; }
    QVariantMap pendingPermission() const { return m_pendingPermission; }
    QVariantMap contextMenu() const { return m_contextMenu; }
    bool contextMenuVisible() const { return m_contextMenuVisible; }

    QString engineName() const;
    QVariantMap engineCapabilities() const;
    QString startupError() const { return m_startupError; }
    QString applicationVersion() const;

    void setStartupError(const QString &message);

    bool saveSession(QString *errorMessage = nullptr);
    void restoreSession();

public slots:
    // Address and navigation.
    Q_INVOKABLE void navigateFromAddress(const QString &input);
    Q_INVOKABLE void navigateTo(const QString &url);
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void reloadOrStop();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void home();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void focusAddress();
    Q_INVOKABLE void focusContent();

    // Tabs.
    Q_INVOKABLE void newTab();
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void closeActiveTab();
    Q_INVOKABLE void activateTab(int index);
    Q_INVOKABLE void moveTab(int from, int to);
    Q_INVOKABLE void nextTab();
    Q_INVOKABLE void previousTab();
    Q_INVOKABLE void reopenClosedTab();

    // Page actions.
    Q_INVOKABLE void toggleBookmark();
    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();
    Q_INVOKABLE void toggleFullScreen();

    // Shell surfaces.
    Q_INVOKABLE void toggleLibrary();
    Q_INVOKABLE void closeLibrary();
    Q_INVOKABLE void openMenu();
    Q_INVOKABLE void closeMenu();
    Q_INVOKABLE void openSettings();
    Q_INVOKABLE void openSettingsPage(int page);
    Q_INVOKABLE void closeSettings();
    Q_INVOKABLE void openDownloads();
    Q_INVOKABLE void closeDownloads();
    Q_INVOKABLE void openAbout();
    Q_INVOKABLE void closeAbout();

    // Downloads.
    Q_INVOKABLE void cancelDownload(int row);
    Q_INVOKABLE void removeDownload(int row);
    Q_INVOKABLE void clearDownloads();

    // Permissions.
    Q_INVOKABLE void resolvePermission(bool allow, bool remember);
    Q_INVOKABLE void dismissPermission();

    // Context menu.
    Q_INVOKABLE void openContextLink();
    Q_INVOKABLE void copyContextLink();
    Q_INVOKABLE void copySelection();
    Q_INVOKABLE void hideContextMenu();
    Q_INVOKABLE void copyText(const QString &text);

    Q_INVOKABLE void showToast(const QString &message);
    Q_INVOKABLE void quit();

signals:
    void activeTabChanged();
    void addressTextChanged();
    void pageTitleChanged();
    void pageUrlChanged();
    void loadingChanged();
    void loadProgressChanged();
    void canGoBackChanged();
    void canGoForwardChanged();
    void bookmarkedChanged();
    void statusTextChanged();
    void toastChanged();
    void fullScreenChanged();
    void zoomPercentChanged();
    void libraryOpenChanged();
    void menuOpenChanged();
    void settingsOpenChanged();
    void settingsPageChanged();
    void downloadsOpenChanged();
    void aboutOpenChanged();
    void pendingPermissionChanged();
    void contextMenuChanged();
    void startupErrorChanged();
    void focusAddressRequested();
    void errorOccurred(const QString &message);

private:
    void wireTabs();
    void wireActiveTab(BrowserTab *tab);
    void emitActiveState();
    void updateAddressText();
    void updateStatus(const QString &text);
    void handleDownloadRequest(EngineDownloadRequest *request);
    void handlePermissionRequest(EnginePermissionRequest *request);
    void handleContextMenu(QObject *request);
    void closeTransientSurfaces();
    void clearPendingPermission();

    EngineManager *m_engines = nullptr;
    TabManager *m_tabs = nullptr;
    BookmarkService *m_bookmarks = nullptr;
    HistoryService *m_history = nullptr;
    DownloadService *m_downloads = nullptr;
    PermissionManager *m_permissions = nullptr;
    SettingsService *m_settings = nullptr;
    SearchService *m_search = nullptr;
    SessionService *m_sessions = nullptr;

    QPointer<BrowserTab> m_connectedTab;
    QPointer<EnginePermissionRequest> m_permissionRequest;
    QVariantMap m_pendingPermission;
    QVariantMap m_contextMenu;
    bool m_contextMenuVisible = false;
    QString m_addressText;
    QString m_statusText;
    QString m_toast;
    QString m_startupError;
    bool m_libraryOpen = false;
    bool m_menuOpen = false;
    bool m_settingsOpen = false;
    int m_settingsPage = 0;
    bool m_downloadsOpen = false;
    bool m_aboutOpen = false;
    bool m_fullScreen = false;
    QTimer *m_toastTimer = nullptr;
    QStringList m_closedTabUrls;
};

} // namespace Kestrel
