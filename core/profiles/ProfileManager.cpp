#include "core/profiles/ProfileManager.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace Kestrel {

namespace {
constexpr auto kIndexFile = "profiles.json";
constexpr auto kProfileFile = "profile.json";

void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}

QString uniqColor(int index)
{
    static const QStringList colors = {
        QStringLiteral("#B4552D"), QStringLiteral("#3E7A5B"),
        QStringLiteral("#4A6FA5"), QStringLiteral("#8A5A9E"),
        QStringLiteral("#A97423"), QStringLiteral("#2F7C86"),
    };
    return colors.at(index % colors.size());
}
} // namespace

ProfileManager::ProfileManager(QObject *parent)
    : QObject(parent)
{
}

QString ProfileManager::defaultDataRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

bool ProfileManager::initialize(const QString &dataRoot, QString *errorMessage)
{
    m_dataRoot = QDir(dataRoot).absolutePath();
    if (!QDir().mkpath(m_dataRoot)) {
        setError(errorMessage, QStringLiteral("Cannot create data root: %1").arg(m_dataRoot));
        return false;
    }

    if (!loadIndex(errorMessage))
        return false;

    if (m_profiles.isEmpty()) {
        if (!createProfileInternal(QStringLiteral("default"), QStringLiteral("Default"),
                                   errorMessage))
            return false;
        m_activeId = QStringLiteral("default");
        if (!saveIndex(errorMessage))
            return false;
    }

    if (m_activeId.isEmpty() || profileById(m_activeId).isEmpty()) {
        m_activeId = m_profiles.first().toMap().value(QStringLiteral("id")).toString();
        if (!saveIndex(errorMessage))
            return false;
    }

    m_startupActiveId = m_activeId;
    emit profilesChanged();
    emit activeProfileChanged();
    return true;
}

QString ProfileManager::activeProfileId() const
{
    return m_activeId;
}

QString ProfileManager::activeProfileDataDir() const
{
    if (m_activeId.isEmpty())
        return {};
    return QDir(m_dataRoot).filePath(QStringLiteral("profiles/%1").arg(m_activeId));
}

QVariantList ProfileManager::profiles() const
{
    return m_profiles;
}

QVariantMap ProfileManager::activeProfile() const
{
    return profileById(m_activeId);
}

QVariantMap ProfileManager::profileById(const QString &id) const
{
    for (const QVariant &entry : m_profiles) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == id)
            return map;
    }
    return {};
}

bool ProfileManager::loadIndex(QString *errorMessage)
{
    const QString path = QDir(m_dataRoot).filePath(QLatin1String(kIndexFile));
    QFile file(path);
    m_profiles.clear();
    m_activeId.clear();

    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly)) {
            setError(errorMessage, QStringLiteral("Cannot read %1: %2")
                                       .arg(path, file.errorString()));
            return false;
        }
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            setError(errorMessage, QStringLiteral("Invalid profile index %1: %2")
                                       .arg(path, parseError.errorString()));
            return false;
        }
        const QJsonObject root = doc.object();
        m_activeId = root.value(QStringLiteral("activeProfile")).toString();
        const QJsonArray profiles = root.value(QStringLiteral("profiles")).toArray();
        for (const QJsonValue &value : profiles) {
            if (!value.isObject())
                continue;
            const QJsonObject obj = value.toObject();
            const QString id = obj.value(QStringLiteral("id")).toString();
            if (id.isEmpty() || !QDir(QDir(m_dataRoot).filePath(QStringLiteral("profiles/%1").arg(id))).exists())
                continue;
            QVariantMap map = obj.toVariantMap();
            map.insert(QStringLiteral("dataDir"), QDir(m_dataRoot)
                                                       .filePath(QStringLiteral("profiles/%1").arg(id)));
            m_profiles.append(map);
        }
    }

    // Recover profile directories not present in the index (crash/upgrade).
    const QDir profilesDir(QDir(m_dataRoot).filePath(QStringLiteral("profiles")));
    const QStringList dirs = profilesDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &dirName : dirs) {
        bool known = false;
        for (const QVariant &entry : m_profiles) {
            if (entry.toMap().value(QStringLiteral("id")).toString() == dirName) {
                known = true;
                break;
            }
        }
        if (known)
            continue;

        QVariantMap map;
        map.insert(QStringLiteral("id"), dirName);
        map.insert(QStringLiteral("name"), dirName);
        map.insert(QStringLiteral("createdAt"), QDateTime::currentSecsSinceEpoch());
        map.insert(QStringLiteral("avatarColor"), uniqColor(static_cast<int>(m_profiles.size())));
        map.insert(QStringLiteral("dataDir"), profilesDir.filePath(dirName));
        m_profiles.append(map);
    }

    return true;
}

bool ProfileManager::saveIndex(QString *errorMessage)
{
    QJsonArray profiles;
    for (const QVariant &entry : m_profiles) {
        const QVariantMap map = entry.toMap();
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), map.value(QStringLiteral("id")).toString());
        obj.insert(QStringLiteral("name"), map.value(QStringLiteral("name")).toString());
        obj.insert(QStringLiteral("createdAt"),
                   map.value(QStringLiteral("createdAt")).toLongLong());
        obj.insert(QStringLiteral("avatarColor"),
                   map.value(QStringLiteral("avatarColor")).toString());
        profiles.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), 1);
    root.insert(QStringLiteral("activeProfile"), m_activeId);
    root.insert(QStringLiteral("profiles"), profiles);

    const QString path = QDir(m_dataRoot).filePath(QLatin1String(kIndexFile));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, QStringLiteral("Cannot write %1: %2")
                                   .arg(path, file.errorString()));
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        setError(errorMessage, QStringLiteral("Cannot commit %1: %2")
                                   .arg(path, file.errorString()));
        return false;
    }
    return true;
}

bool ProfileManager::createProfile(const QString &name, QString *errorMessage)
{
    const QString cleanName = sanitizeName(name);
    if (cleanName.isEmpty()) {
        setError(errorMessage, QStringLiteral("Profile name must not be empty"));
        return false;
    }
    const QString id = makeId();
    if (!createProfileInternal(id, cleanName, errorMessage))
        return false;
    if (!saveIndex(errorMessage))
        return false;
    emit profilesChanged();
    return true;
}

bool ProfileManager::createProfile(const QString &name)
{
    return createProfile(name, nullptr);
}

bool ProfileManager::createProfileInternal(const QString &id, const QString &name,
                                           QString *errorMessage)
{
    const QString dirPath = QDir(m_dataRoot).filePath(QStringLiteral("profiles/%1").arg(id));
    if (!QDir().mkpath(dirPath)) {
        setError(errorMessage, QStringLiteral("Cannot create profile directory: %1").arg(dirPath));
        return false;
    }

    const QString webEngineDir = QDir(dirPath).filePath(QStringLiteral("webengine"));
    if (!QDir().mkpath(webEngineDir)) {
        setError(errorMessage,
                 QStringLiteral("Cannot create profile storage: %1").arg(webEngineDir));
        return false;
    }

    QVariantMap map;
    map.insert(QStringLiteral("id"), id);
    map.insert(QStringLiteral("name"), name);
    map.insert(QStringLiteral("createdAt"), QDateTime::currentSecsSinceEpoch());
    map.insert(QStringLiteral("avatarColor"), uniqColor(static_cast<int>(m_profiles.size())));
    map.insert(QStringLiteral("dataDir"), dirPath);

    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("name"), name);
    obj.insert(QStringLiteral("createdAt"), map.value(QStringLiteral("createdAt")).toLongLong());
    obj.insert(QStringLiteral("avatarColor"), map.value(QStringLiteral("avatarColor")).toString());

    QSaveFile file(QDir(dirPath).filePath(QLatin1String(kProfileFile)));
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, QStringLiteral("Cannot write profile metadata: %1")
                                   .arg(file.errorString()));
        return false;
    }
    file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        setError(errorMessage, QStringLiteral("Cannot commit profile metadata: %1")
                                   .arg(file.errorString()));
        return false;
    }

    m_profiles.append(map);
    return true;
}

bool ProfileManager::selectProfile(const QString &id, QString *errorMessage)
{
    if (profileById(id).isEmpty()) {
        setError(errorMessage, QStringLiteral("Unknown profile: %1").arg(id));
        emit errorOccurred(QStringLiteral("Unknown profile: %1").arg(id));
        return false;
    }
    if (m_activeId == id)
        return true;

    m_activeId = id;
    if (!saveIndex(errorMessage))
        return false;

    m_requiresRestart = (m_startupActiveId != m_activeId);
    emit activeProfileChanged();
    emit requiresRestartChanged();
    return true;
}

bool ProfileManager::selectProfile(const QString &id)
{
    return selectProfile(id, nullptr);
}

QString ProfileManager::makeId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString ProfileManager::sanitizeName(const QString &name)
{
    QString clean = name.trimmed();
    clean.remove(QRegularExpression(QStringLiteral("[\\x00-\\x1f]")));
    if (clean.size() > 64)
        clean.truncate(64);
    return clean;
}

} // namespace Kestrel
