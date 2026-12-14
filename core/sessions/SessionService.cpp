#include "core/sessions/SessionService.h"

#include "core/storage/Database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}
} // namespace

SessionService::SessionService(Database *database)
    : m_database(database)
{
}

bool SessionService::save(const QVector<SessionTab> &tabs, QString *errorMessage)
{
    if (!m_database || !m_database->isOpen()) {
        setError(errorMessage, QStringLiteral("Database is not open"));
        return false;
    }

    QSqlDatabase db = m_database->handle();
    if (!db.transaction()) {
        setError(errorMessage, QStringLiteral("Cannot begin session save: %1")
                                   .arg(db.lastError().text()));
        return false;
    }

    auto fail = [&](const QSqlQuery &query) {
        setError(errorMessage, QStringLiteral("Cannot save session: %1")
                                   .arg(query.lastError().text()));
        db.rollback();
        return false;
    };

    QSqlQuery clear(db);
    if (!clear.exec(QStringLiteral("DELETE FROM session_tabs")))
        return fail(clear);
    if (!clear.exec(QStringLiteral("DELETE FROM sessions")))
        return fail(clear);

    QSqlQuery session(db);
    session.prepare(QStringLiteral(
        "INSERT INTO sessions(name, created_at, is_current) "
        "VALUES('Current session', :now, 1)"));
    session.bindValue(QStringLiteral(":now"), QDateTime::currentSecsSinceEpoch());
    if (!session.exec())
        return fail(session);
    const qint64 sessionId = session.lastInsertId().toLongLong();

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral(
        "INSERT INTO session_tabs(session_id, tab_index, url, title, is_active) "
        "VALUES(:session, :index, :url, :title, :active)"));

    int index = 0;
    bool anyActive = false;
    for (const SessionTab &tab : tabs) {
        const QUrl url = tab.url;
        if (!url.isValid() || url.isEmpty() || url.scheme() == QStringLiteral("kestrel"))
            continue;
        insert.bindValue(QStringLiteral(":session"), sessionId);
        insert.bindValue(QStringLiteral(":index"), index++);
        insert.bindValue(QStringLiteral(":url"), url.toString(QUrl::FullyEncoded));
        insert.bindValue(QStringLiteral(":title"), tab.title);
        const bool active = tab.active && !anyActive;
        insert.bindValue(QStringLiteral(":active"), active ? 1 : 0);
        if (active)
            anyActive = true;
        if (!insert.exec())
            return fail(insert);
        insert.finish();
    }

    if (!db.commit()) {
        setError(errorMessage, QStringLiteral("Cannot commit session save: %1")
                                   .arg(db.lastError().text()));
        db.rollback();
        return false;
    }
    return true;
}

QVector<SessionTab> SessionService::restore(bool *found) const
{
    QVector<SessionTab> tabs;
    if (found)
        *found = false;
    if (!m_database || !m_database->isOpen())
        return tabs;

    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral(
            "SELECT t.url, t.title, t.is_active "
            "FROM session_tabs t JOIN sessions s ON s.id = t.session_id "
            "WHERE s.is_current = 1 ORDER BY t.tab_index ASC"))) {
        return tabs;
    }

    while (query.next()) {
        SessionTab tab;
        tab.url = QUrl(query.value(0).toString());
        tab.title = query.value(1).toString();
        tab.active = query.value(2).toInt() != 0;
        if (tab.url.isValid() && !tab.url.isEmpty())
            tabs.append(tab);
    }
    if (found)
        *found = !tabs.isEmpty();
    return tabs;
}

bool SessionService::clear(QString *errorMessage) const
{
    if (!m_database || !m_database->isOpen()) {
        setError(errorMessage, QStringLiteral("Database is not open"));
        return false;
    }
    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral("DELETE FROM session_tabs")))
        return false;
    if (!query.exec(QStringLiteral("DELETE FROM sessions")))
        return false;
    return true;
}

} // namespace Kestrel
