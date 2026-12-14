#pragma once

#include "app/BrowserController.h"
#include "core/permissions/PermissionManager.h"
#include "core/profiles/ProfileManager.h"
#include "core/sessions/SessionService.h"
#include "core/storage/Database.h"
#include "core/tabs/TabManager.h"
#include "customization/animations/MotionManager.h"
#include "customization/components/ComponentRegistry.h"
#include "customization/layouts/LayoutManager.h"
#include "customization/themes/ThemeManager.h"
#include "engines/engine-manager/EngineManager.h"
#include "services/bookmarks/BookmarkService.h"
#include "services/downloads/DownloadService.h"
#include "services/history/HistoryService.h"
#include "services/search/SearchService.h"
#include "services/settings/SettingsService.h"

#include <QObject>
#include <QString>

class QQmlEngine;

namespace Kestrel {

/**
 * Composition root.
 *
 * Constructs services in dependency order, initializes the active profile and
 * engine, and hands QML a small set of context objects. Startup failures are
 * reported to the caller instead of being hidden behind a non-functional UI.
 */
class Application : public QObject
{
    Q_OBJECT

public:
    explicit Application(QObject *parent = nullptr);

    bool initialize(QQmlEngine *qmlEngine, QString *errorMessage = nullptr);

    QString dataDir() const;
    QString userThemesDir() const;
    QString userLayoutsDir() const;

    ProfileManager *profiles() { return &m_profiles; }
    SettingsService *settings() { return &m_settings; }
    BookmarkService *bookmarks() { return &m_bookmarks; }
    HistoryService *history() { return &m_history; }
    DownloadService *downloads() { return &m_downloads; }
    PermissionManager *permissions() { return &m_permissions; }
    SearchService *search() { return &m_search; }
    ThemeManager *themes() { return &m_themes; }
    LayoutManager *layouts() { return &m_layouts; }
    MotionManager *motion() { return &m_motion; }
    ComponentRegistry *components() { return &m_components; }
    EngineManager *engines() { return &m_engines; }
    TabManager *tabs() { return &m_tabs; }
    BrowserController *controller() { return &m_controller; }

private:
    Database m_database;
    ProfileManager m_profiles;
    SettingsService m_settings;
    BookmarkService m_bookmarks;
    HistoryService m_history;
    DownloadService m_downloads;
    PermissionManager m_permissions;
    SessionService m_sessions;
    SearchService m_search;
    ThemeManager m_themes;
    LayoutManager m_layouts;
    MotionManager m_motion;
    ComponentRegistry m_components;
    EngineManager m_engines;
    TabManager m_tabs;
    BrowserController m_controller;
    QString m_dataDir;
    bool m_initialized = false;
};

} // namespace Kestrel
