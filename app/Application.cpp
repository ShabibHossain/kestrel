#include "app/Application.h"

#include "engines/chromium/ChromiumEngine.h"
#include "engines/gecko/GeckoEngine.h"

#include <QCoreApplication>
#include <QDir>
#include <QQmlEngine>

#include <memory>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}
} // namespace

Application::Application(QObject *parent)
    : QObject(parent)
    , m_bookmarks(&m_database)
    , m_history(&m_database)
    , m_downloads(&m_database, &m_settings)
    , m_permissions(&m_database)
    , m_sessions(&m_database)
    , m_search(&m_settings)
    , m_themes(&m_settings)
    , m_layouts(&m_settings)
    , m_motion(&m_settings)
    , m_components(&m_layouts)
    , m_tabs(&m_engines, &m_history, &m_bookmarks)
    , m_controller(&m_engines, &m_tabs, &m_bookmarks, &m_history, &m_downloads,
                   &m_permissions, &m_settings, &m_search, &m_sessions)
{
}

QString Application::dataDir() const
{
    return m_dataDir;
}

QString Application::userThemesDir() const
{
    return m_dataDir.isEmpty() ? QString()
                               : QDir(m_dataDir).filePath(QStringLiteral("themes"));
}

QString Application::userLayoutsDir() const
{
    return m_dataDir.isEmpty() ? QString()
                               : QDir(m_dataDir).filePath(QStringLiteral("layouts"));
}

bool Application::initialize(QQmlEngine *qmlEngine, QString *errorMessage)
{
    if (m_initialized)
        return true;
    if (!qmlEngine) {
        setError(errorMessage, QStringLiteral("No QML engine was supplied"));
        return false;
    }

    const QString dataRoot = qEnvironmentVariableIsSet("KESTREL_DATA_DIR")
        ? qEnvironmentVariable("KESTREL_DATA_DIR")
        : ProfileManager::defaultDataRoot();

    QString error;
    if (!m_profiles.initialize(dataRoot, &error)) {
        setError(errorMessage, QStringLiteral("Profile setup failed: %1").arg(error));
        return false;
    }

    m_dataDir = m_profiles.activeProfileDataDir();
    if (!QDir().mkpath(m_dataDir)) {
        setError(errorMessage,
                 QStringLiteral("Cannot create the profile directory: %1").arg(m_dataDir));
        return false;
    }

    if (!m_database.open(QDir(m_dataDir).filePath(QStringLiteral("kestrel.db")), &error)
        || !m_database.migrate(&error)) {
        setError(errorMessage, QStringLiteral("Database setup failed: %1").arg(error));
        return false;
    }

    if (!m_settings.initialize(&m_database,
                               QStringLiteral(":/data/schemas/settings.schema.json"),
                               &error)) {
        setError(errorMessage, QStringLiteral("Settings setup failed: %1").arg(error));
        return false;
    }

    if (!m_search.initialize(
            QStringLiteral(":/data/defaults/search-providers.json"),
            QDir(m_dataDir).filePath(QStringLiteral("search-providers.json")),
            &error)) {
        setError(errorMessage, QStringLiteral("Search setup failed: %1").arg(error));
        return false;
    }

    if (!m_themes.initialize(QStringLiteral(":/data/defaults/themes"),
                             userThemesDir(), &error)) {
        setError(errorMessage, QStringLiteral("Theme setup failed: %1").arg(error));
        return false;
    }

    if (!m_layouts.initialize(QStringLiteral(":/data/defaults/layouts"),
                              userLayoutsDir(), &error)) {
        setError(errorMessage, QStringLiteral("Layout setup failed: %1").arg(error));
        return false;
    }

    if (!m_motion.initialize(&m_themes, &error)) {
        setError(errorMessage, QStringLiteral("Motion setup failed: %1").arg(error));
        return false;
    }

    m_engines.registerEngine(
        std::make_unique<ChromiumEngine>(qmlEngine, nullptr));
    m_engines.registerEngine(std::make_unique<GeckoEngine>());

    EngineInitOptions options;
    options.profileDataDir = m_dataDir;
    options.profileId = m_profiles.activeProfileId();
    options.profileName = m_profiles.activeProfile()
                              .value(QStringLiteral("name")).toString();
    options.applicationVersion = QCoreApplication::applicationVersion();
    if (!m_engines.initializeActive(options, &error)) {
        setError(errorMessage, QStringLiteral("Rendering engine failed to start: %1")
                                   .arg(error));
        return false;
    }

    if (!m_engines.setActiveEngine(QStringLiteral("chromium"), &error)) {
        setError(errorMessage, QStringLiteral("Chromium engine unavailable: %1").arg(error));
        return false;
    }

    m_controller.restoreSession();
    m_initialized = true;
    return true;
}

} // namespace Kestrel
