#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>

namespace Kestrel {

/**
 * Discovers and creates browser profiles.
 *
 * A profile is a directory containing profile.json, kestrel.db and the
 * WebEngine storage subtree. The profile index lives at <root>/profiles.json
 * so the active profile can be selected before a profile database exists.
 *
 * Switching the active profile while running requires a restart: every service
 * and the WebEngine profile are bound to the current data directory. The API
 * therefore reports requiresRestart instead of pretending to hot-swap.
 */
class ProfileManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY profilesChanged)
    Q_PROPERTY(QVariantMap activeProfile READ activeProfile NOTIFY activeProfileChanged)
    Q_PROPERTY(bool requiresRestart READ requiresRestart NOTIFY requiresRestartChanged)

public:
    explicit ProfileManager(QObject *parent = nullptr);

    static QString defaultDataRoot();

    bool initialize(const QString &dataRoot, QString *errorMessage = nullptr);

    QString dataRoot() const { return m_dataRoot; }
    QString activeProfileId() const;
    QString activeProfileDataDir() const;
    QVariantList profiles() const;
    QVariantMap activeProfile() const;
    bool requiresRestart() const { return m_requiresRestart; }

    bool createProfile(const QString &name, QString *errorMessage);
    Q_INVOKABLE bool createProfile(const QString &name);
    bool selectProfile(const QString &id, QString *errorMessage);
    Q_INVOKABLE bool selectProfile(const QString &id);

signals:
    void profilesChanged();
    void activeProfileChanged();
    void requiresRestartChanged();
    void errorOccurred(const QString &message);

private:
    bool loadIndex(QString *errorMessage);
    bool saveIndex(QString *errorMessage);
    bool createProfileInternal(const QString &id, const QString &name,
                               QString *errorMessage);
    QVariantMap profileById(const QString &id) const;
    static QString makeId();
    static QString sanitizeName(const QString &name);

    QString m_dataRoot;
    QString m_activeId;
    QString m_startupActiveId;
    bool m_requiresRestart = false;
    QVariantList m_profiles;
};

} // namespace Kestrel
