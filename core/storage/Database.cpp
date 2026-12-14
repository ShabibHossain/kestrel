#include "core/storage/Database.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}
} // namespace

Database::Database()
    : m_connectionName(QStringLiteral("kestrel-%1")
                           .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)))
{
}

Database::~Database()
{
    if (m_connectionName.isEmpty())
        return;

    const QString connectionName = m_connectionName;
    {
        QSqlDatabase db = QSqlDatabase::database(connectionName, false);
        if (db.isOpen())
            db.close();
    }
    m_connectionName.clear();
    QSqlDatabase::removeDatabase(connectionName);
}

bool Database::open(const QString &filePath, QString *errorMessage)
{
    if (m_open)
        return true;

    QFileInfo info(filePath);
    if (!QDir().mkpath(info.absolutePath())) {
        setError(errorMessage, QStringLiteral("Cannot create data directory: %1")
                                   .arg(info.absolutePath()));
        return false;
    }

    const QString connectionName = m_connectionName;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                    connectionName);
        db.setDatabaseName(info.absoluteFilePath());
        if (!db.open()) {
            setError(errorMessage, QStringLiteral("Cannot open database %1: %2")
                                       .arg(info.absoluteFilePath(), db.lastError().text()));
            QSqlDatabase::removeDatabase(connectionName);
            m_connectionName.clear();
            return false;
        }

        QSqlQuery pragma(db);
        const QStringList pragmas = {
            QStringLiteral("PRAGMA foreign_keys = ON"),
            QStringLiteral("PRAGMA journal_mode = WAL"),
            QStringLiteral("PRAGMA synchronous = NORMAL"),
            QStringLiteral("PRAGMA busy_timeout = 5000"),
        };
        for (const QString &sql : pragmas) {
            if (!pragma.exec(sql)) {
                setError(errorMessage, QStringLiteral("Failed to apply %1: %2")
                                           .arg(sql, pragma.lastError().text()));
                db.close();
                QSqlDatabase::removeDatabase(connectionName);
                m_connectionName.clear();
                return false;
            }
        }
    }

    m_filePath = info.absoluteFilePath();
    m_open = true;
    return true;
}

QSqlDatabase Database::handle() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool Database::exec(const QString &sql, QString *errorMessage)
{
    QSqlQuery query(handle());
    if (!query.exec(sql)) {
        setError(errorMessage, QStringLiteral("SQL failed: %1\n%2")
                                   .arg(sql, query.lastError().text()));
        return false;
    }
    return true;
}

bool Database::migrate(QString *errorMessage)
{
    if (!m_open) {
        setError(errorMessage, QStringLiteral("Database is not open"));
        return false;
    }

    QSqlQuery versionQuery(handle());
    if (!versionQuery.exec(QStringLiteral("PRAGMA user_version"))
        || !versionQuery.next()) {
        setError(errorMessage, QStringLiteral("Cannot read schema version: %1")
                                   .arg(versionQuery.lastError().text()));
        return false;
    }
    const int version = versionQuery.value(0).toInt();
    versionQuery.finish();

    if (version > kSchemaVersion) {
        setError(errorMessage,
                 QStringLiteral("Database schema version %1 is newer than this "
                                "build supports (%2)")
                     .arg(version)
                     .arg(kSchemaVersion));
        return false;
    }
    if (version == kSchemaVersion)
        return true;

    QSqlDatabase db = handle();
    if (!db.transaction()) {
        setError(errorMessage, QStringLiteral("Cannot begin migration: %1")
                                   .arg(db.lastError().text()));
        return false;
    }

    bool ok = true;
    if (version < 1)
        ok = applyVersion1(errorMessage);

    if (ok) {
        QSqlQuery setVersion(db);
        ok = setVersion.exec(QStringLiteral("PRAGMA user_version = %1")
                                 .arg(kSchemaVersion));
        if (!ok)
            setError(errorMessage, QStringLiteral("Cannot set schema version: %1")
                                       .arg(setVersion.lastError().text()));
    }

    if (!ok) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        setError(errorMessage, QStringLiteral("Cannot commit migration: %1")
                                   .arg(db.lastError().text()));
        db.rollback();
        return false;
    }
    return true;
}

bool Database::applyVersion1(QString *errorMessage)
{
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS meta ("
            "  key TEXT PRIMARY KEY,"
            "  value TEXT NOT NULL"
            ")"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS history ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  url TEXT NOT NULL,"
            "  title TEXT NOT NULL DEFAULT '',"
            "  visited_at INTEGER NOT NULL"
            ")"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_visited "
                       "ON history(visited_at DESC)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_url "
                       "ON history(url)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS bookmarks ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  url TEXT NOT NULL UNIQUE,"
            "  title TEXT NOT NULL DEFAULT '',"
            "  folder TEXT NOT NULL DEFAULT '',"
            "  created_at INTEGER NOT NULL,"
            "  position INTEGER NOT NULL DEFAULT 0"
            ")"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_bookmarks_position "
                       "ON bookmarks(position, id)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS downloads ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  url TEXT NOT NULL,"
            "  file_path TEXT NOT NULL,"
            "  file_name TEXT NOT NULL,"
            "  mime_type TEXT NOT NULL DEFAULT '',"
            "  total_bytes INTEGER NOT NULL DEFAULT 0,"
            "  received_bytes INTEGER NOT NULL DEFAULT 0,"
            "  state INTEGER NOT NULL DEFAULT 0,"
            "  interrupt_reason TEXT NOT NULL DEFAULT '',"
            "  started_at INTEGER NOT NULL,"
            "  finished_at INTEGER"
            ")"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_downloads_started "
                       "ON downloads(started_at DESC)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS settings ("
            "  key TEXT PRIMARY KEY,"
            "  value TEXT NOT NULL"
            ")"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS permissions ("
            "  origin TEXT NOT NULL,"
            "  type TEXT NOT NULL,"
            "  decision INTEGER NOT NULL,"
            "  updated_at INTEGER NOT NULL,"
            "  PRIMARY KEY(origin, type)"
            ")"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS sessions ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  name TEXT NOT NULL,"
            "  created_at INTEGER NOT NULL,"
            "  is_current INTEGER NOT NULL DEFAULT 0"
            ")"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS session_tabs ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  session_id INTEGER NOT NULL REFERENCES sessions(id) ON DELETE CASCADE,"
            "  tab_index INTEGER NOT NULL,"
            "  url TEXT NOT NULL,"
            "  title TEXT NOT NULL DEFAULT '',"
            "  is_active INTEGER NOT NULL DEFAULT 0"
            ")"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_session_tabs "
                       "ON session_tabs(session_id, tab_index)"),
    };

    for (const QString &sql : statements) {
        if (!exec(sql, errorMessage))
            return false;
    }

    QSqlQuery meta(handle());
    meta.prepare(QStringLiteral(
        "INSERT INTO meta(key, value) VALUES('created_at', :now) "
        "ON CONFLICT(key) DO NOTHING"));
    meta.bindValue(QStringLiteral(":now"),
                   QString::number(QDateTime::currentSecsSinceEpoch()));
    if (!meta.exec()) {
        setError(errorMessage, QStringLiteral("Cannot write meta: %1")
                                   .arg(meta.lastError().text()));
        return false;
    }
    return true;
}

} // namespace Kestrel
