#include "engines/chromium/ChromiumEngine.h"

#include "engines/chromium/ChromiumPage.h"

#include <QDir>
#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QWebEngineProfile>

#include <qtwebenginecoreversion.h>

#include <cstdio>

namespace Kestrel {

ChromiumEngine::ChromiumEngine(QQmlEngine *qmlEngine, QObject *parent)
    : QObject(parent)
    , m_qmlEngine(qmlEngine)
{
}

ChromiumEngine::~ChromiumEngine() = default;

QString ChromiumEngine::version() const
{
    return QString::fromLatin1(QTWEBENGINECORE_VERSION_STR);
}

bool ChromiumEngine::isAvailable(QString *reason) const
{
    if (m_qmlEngine && m_initialized)
        return true;
    if (reason) {
        *reason = m_initializationError.isEmpty()
            ? QStringLiteral("Chromium engine has not been initialized")
            : m_initializationError;
    }
    return true; // compiled and supported; initialization state is separate
}

EngineCapabilities ChromiumEngine::capabilities() const
{
    EngineCapabilities caps;
    caps.javaScript = true;
    caps.downloads = true;
    caps.permissions = true;
    caps.persistentProfiles = true;
    caps.siteIsolation = true;
    caps.fullScreen = true;
    // Not implemented yet in the adapter. Do not claim them.
    caps.devTools = false;
    caps.findInPage = false;
    caps.printToPdf = false;
    return caps;
}

bool ChromiumEngine::initialize(const EngineInitOptions &options,
                                QString *errorMessage)
{
    if (m_initialized)
        return true;
    if (!m_qmlEngine) {
        m_initializationError = QStringLiteral("No QML engine available");
        if (errorMessage)
            *errorMessage = m_initializationError;
        return false;
    }
    if (options.profileDataDir.isEmpty()) {
        m_initializationError = QStringLiteral("No profile data directory supplied");
        if (errorMessage)
            *errorMessage = m_initializationError;
        return false;
    }

    m_profileDataDir = options.profileDataDir;
    const QString storagePath = QDir(m_profileDataDir)
                                    .filePath(QStringLiteral("webengine/storage"));
    const QString cachePath = QDir(m_profileDataDir)
                                  .filePath(QStringLiteral("webengine/cache"));
    if (!QDir().mkpath(storagePath) || !QDir().mkpath(cachePath)) {
        m_initializationError = QStringLiteral("Cannot create WebEngine storage directories");
        if (errorMessage)
            *errorMessage = m_initializationError;
        return false;
    }

    QQmlComponent component(m_qmlEngine,
                            QUrl(QStringLiteral("qrc:/engines/chromium/qml/"
                                                "ChromiumProfile.qml")));
    if (component.isError()) {
        m_initializationError = component.errorString();
        if (errorMessage)
            *errorMessage = m_initializationError;
        return false;
    }

    QObject *profile = component.create();
    if (!profile) {
        m_initializationError = QStringLiteral("ChromiumProfile.qml did not create a profile");
        if (errorMessage)
            *errorMessage = m_initializationError;
        return false;
    }
    profile->setParent(this);

    QString storageName = options.profileId;
    storageName.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")),
                        QStringLiteral("-"));
    if (storageName.isEmpty())
        storageName = QStringLiteral("default");
    profile->setProperty("storageName", QStringLiteral("kestrel-%1").arg(storageName));
    profile->setProperty("persistentStoragePath", storagePath);
    profile->setProperty("cachePath", cachePath);

    const QString baseUserAgent = QWebEngineProfile::defaultProfile()->httpUserAgent();
    const QString appVersion = options.applicationVersion.isEmpty()
        ? QStringLiteral("0.1.0")
        : options.applicationVersion;
    profile->setProperty("httpUserAgent",
                         QStringLiteral("%1 Kestrel/%2").arg(baseUserAgent, appVersion));

    m_profile = profile;
    m_initialized = true;
    m_initializationError.clear();
    return true;
}

IBrowserPage *ChromiumEngine::createPage(QObject *parent)
{
    if (!m_initialized || !m_profile || !m_qmlEngine) {
        if (parent) {
            // Return null: callers must handle initialization failure honestly.
        }
        return nullptr;
    }
    return new ChromiumPage(this, m_qmlEngine, m_profile, parent);
}

QVariantMap ChromiumEngine::info() const
{
    QVariantMap map = IBrowserEngine::info();
    map.insert(QStringLiteral("capabilities"), capabilities().toVariantMap());
    map.insert(QStringLiteral("chromiumVersion"), version());
    map.insert(QStringLiteral("initialized"), m_initialized);
    map.insert(QStringLiteral("profileDataDir"), m_profileDataDir);
    return map;
}

} // namespace Kestrel
