#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

namespace Kestrel {

class Database;

/**
 * Persistent site-permission decisions.
 *
 * Absence of a row means "ask". The broker never grants a permission implicitly
 * and only stores decisions for permission types the engine declares as
 * persistent. Non-persistent requests are decided once.
 */
class PermissionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int storedCount READ storedCount NOTIFY changed)

public:
    enum Decision {
        Ask = 0,
        Granted = 1,
        Denied = 2,
    };
    Q_ENUM(Decision)

    explicit PermissionManager(Database *database, QObject *parent = nullptr);

    Decision decision(const QUrl &origin, const QString &type) const;
    bool setDecision(const QUrl &origin, const QString &type, Decision decision);
    bool clearOrigin(const QUrl &origin);
    Q_INVOKABLE bool clearAll();
    int storedCount() const;
    Q_INVOKABLE void refreshCount();

    Q_INVOKABLE QVariantList storedPermissions() const;

    static QString normalizedOrigin(const QUrl &origin);

signals:
    void changed();
    void errorOccurred(const QString &message);

private:
    Database *m_database = nullptr;
    int m_storedCount = 0;
};

} // namespace Kestrel
