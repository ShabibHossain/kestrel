#pragma once

#include <QSqlDatabase>
#include <QString>

namespace Kestrel {

/**
 * Owns one SQLite connection for one browser profile.
 *
 * The connection is private to this object (unique connection name), WAL mode
 * is enabled, and schema migrations are transactional. Database access is
 * main-thread only in the current architecture; queries are short.
 */
class Database
{
public:
    Database();
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool open(const QString &filePath, QString *errorMessage = nullptr);
    bool migrate(QString *errorMessage = nullptr);

    bool isOpen() const { return m_open; }
    QSqlDatabase handle() const;
    QString filePath() const { return m_filePath; }

    static constexpr int kSchemaVersion = 1;

private:
    bool applyVersion1(QString *errorMessage);
    bool exec(const QString &sql, QString *errorMessage);

    QString m_connectionName;
    QString m_filePath;
    bool m_open = false;
};

} // namespace Kestrel
