#include "core/permissions/PermissionManager.h"

#include "core/storage/Database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QUrl>

namespace Kestrel {

PermissionManager::PermissionManager(Database *database, QObject *parent)
    : QObject(parent)
    , m_database(database)
{
    refreshCount();
}

QString PermissionManager::normalizedOrigin(const QUrl &origin)
{
    if (!origin.isValid())
        return {};
    QString scheme = origin.scheme().toLower();
    if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https"))
        return {};
    QString host = origin.host().toLower();
    if (host.isEmpty())
        return {};
    const int port = origin.port();
    const bool defaultPort = (scheme == QStringLiteral("https") && port == 443)
        || (scheme == QStringLiteral("http") && port == 80) || port == -1;
    return defaultPort ? QStringLiteral("%1://%2").arg(scheme, host)
                       : QStringLiteral("%1://%2:%3").arg(scheme, host).arg(port);
}

PermissionManager::Decision PermissionManager::decision(const QUrl &origin,
                                                         const QString &type) const
{
    if (!m_database || !m_database->isOpen())
        return Ask;
    const QString originKey = normalizedOrigin(origin);
    if (originKey.isEmpty())
        return Ask;

    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral(
        "SELECT decision FROM permissions WHERE origin = :origin AND type = :type"));
    query.bindValue(QStringLiteral(":origin"), originKey);
    query.bindValue(QStringLiteral(":type"), type);
    if (!query.exec() || !query.next())
        return Ask;
    const int value = query.value(0).toInt();
    if (value == Granted || value == Denied)
        return static_cast<Decision>(value);
    return Ask;
}

bool PermissionManager::setDecision(const QUrl &origin, const QString &type,
                                    Decision decision)
{
    if (!m_database || !m_database->isOpen())
        return false;
    const QString originKey = normalizedOrigin(origin);
    if (originKey.isEmpty() || type.isEmpty()) {
        emit errorOccurred(QStringLiteral("Invalid permission origin or type"));
        return false;
    }

    if (decision == Ask) {
        QSqlQuery remove(m_database->handle());
        remove.prepare(QStringLiteral(
            "DELETE FROM permissions WHERE origin = :origin AND type = :type"));
        remove.bindValue(QStringLiteral(":origin"), originKey);
        remove.bindValue(QStringLiteral(":type"), type);
        if (!remove.exec())
            return false;
    } else {
        QSqlQuery query(m_database->handle());
        query.prepare(QStringLiteral(
            "INSERT INTO permissions(origin, type, decision, updated_at) "
            "VALUES(:origin, :type, :decision, :updated) "
            "ON CONFLICT(origin, type) DO UPDATE SET decision = excluded.decision, "
            "updated_at = excluded.updated_at"));
        query.bindValue(QStringLiteral(":origin"), originKey);
        query.bindValue(QStringLiteral(":type"), type);
        query.bindValue(QStringLiteral(":decision"), static_cast<int>(decision));
        query.bindValue(QStringLiteral(":updated"), QDateTime::currentSecsSinceEpoch());
        if (!query.exec()) {
            emit errorOccurred(QStringLiteral("Cannot store permission: %1")
                                   .arg(query.lastError().text()));
            return false;
        }
    }

    refreshCount();
    emit changed();
    return true;
}

bool PermissionManager::clearOrigin(const QUrl &origin)
{
    if (!m_database || !m_database->isOpen())
        return false;
    const QString originKey = normalizedOrigin(origin);
    if (originKey.isEmpty())
        return false;
    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral("DELETE FROM permissions WHERE origin = :origin"));
    query.bindValue(QStringLiteral(":origin"), originKey);
    if (!query.exec())
        return false;
    refreshCount();
    emit changed();
    return true;
}

bool PermissionManager::clearAll()
{
    if (!m_database || !m_database->isOpen())
        return false;
    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral("DELETE FROM permissions"))) {
        emit errorOccurred(QStringLiteral("Cannot clear permissions: %1")
                               .arg(query.lastError().text()));
        return false;
    }
    refreshCount();
    emit changed();
    return true;
}

int PermissionManager::storedCount() const
{
    return m_storedCount;
}

void PermissionManager::refreshCount()
{
    int count = 0;
    if (m_database && m_database->isOpen()) {
        QSqlQuery query(m_database->handle());
        if (query.exec(QStringLiteral("SELECT COUNT(*) FROM permissions"))
            && query.next()) {
            count = query.value(0).toInt();
        }
    }
    if (m_storedCount != count) {
        m_storedCount = count;
        emit changed();
    }
}

QVariantList PermissionManager::storedPermissions() const
{
    QVariantList result;
    if (!m_database || !m_database->isOpen())
        return result;
    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral(
            "SELECT origin, type, decision FROM permissions ORDER BY origin, type"))) {
        return result;
    }
    while (query.next()) {
        result.append(QVariantMap{
            {QStringLiteral("origin"), query.value(0).toString()},
            {QStringLiteral("type"), query.value(1).toString()},
            {QStringLiteral("decision"), query.value(2).toInt()},
        });
    }
    return result;
}

} // namespace Kestrel
