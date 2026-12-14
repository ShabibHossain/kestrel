#include "services/history/HistoryService.h"

#include "core/storage/Database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

namespace Kestrel {

namespace {
QString domainOf(const QUrl &url)
{
    const QString host = url.host();
    return host.startsWith(QStringLiteral("www.")) ? host.mid(4) : host;
}

QString initialOf(const QString &title, const QUrl &url)
{
    const QString source = title.trimmed().isEmpty() ? domainOf(url) : title.trimmed();
    return source.isEmpty() ? QStringLiteral("?") : source.left(1).toUpper();
}
} // namespace

HistoryService::HistoryService(Database *database, QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
{
    refresh();
}

int HistoryService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant HistoryService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case UrlRole:
        return item.url;
    case TitleRole:
        return displayTitle(item);
    case DomainRole:
        return domainOf(item.url);
    case InitialRole:
        return initialOf(item.title, item.url);
    case VisitedAtRole:
        return item.visitedAt;
    case VisitCountRole:
        return item.visits;
    default:
        return {};
    }
}

QHash<int, QByteArray> HistoryService::roleNames() const
{
    return {
        {UrlRole, "url"},
        {TitleRole, "title"},
        {DomainRole, "domain"},
        {InitialRole, "initial"},
        {VisitedAtRole, "visitedAt"},
        {VisitCountRole, "visits"},
    };
}

QString HistoryService::displayTitle(const Item &item) const
{
    if (!item.title.trimmed().isEmpty())
        return item.title.trimmed();
    return item.url.host().isEmpty() ? item.url.toString() : item.url.host();
}

void HistoryService::setFilter(const QString &filter)
{
    if (m_filter == filter)
        return;
    m_filter = filter;
    emit filterChanged();
    refresh();
}

bool HistoryService::addVisit(const QUrl &url, const QString &title)
{
    if (!m_database || !m_database->isOpen())
        return false;
    if (!url.isValid() || url.isEmpty())
        return false;
    const QString scheme = url.scheme().toLower();
    if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")
        && scheme != QStringLiteral("file")) {
        return false;
    }

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const QString encoded = url.toString(QUrl::FullyEncoded);

    // Collapse immediate duplicate navigations (reloads/redirect settles).
    QSqlQuery recent(m_database->handle());
    recent.prepare(QStringLiteral(
        "SELECT url, visited_at FROM history ORDER BY id DESC LIMIT 1"));
    if (recent.exec() && recent.next()) {
        if (recent.value(0).toString() == encoded
            && now - recent.value(1).toLongLong() < 5) {
            return false;
        }
    }

    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral(
        "INSERT INTO history(url, title, visited_at) VALUES(:url, :title, :visited)"));
    query.bindValue(QStringLiteral(":url"), encoded);
    query.bindValue(QStringLiteral(":title"), title.trimmed());
    query.bindValue(QStringLiteral(":visited"), now);
    if (!query.exec()) {
        emit errorOccurred(QStringLiteral("Cannot record history: %1")
                               .arg(query.lastError().text()));
        return false;
    }
    refresh();
    return true;
}

void HistoryService::refresh()
{
    if (!m_database || !m_database->isOpen())
        return;

    QString sql = QStringLiteral(
        "SELECT url, MAX(title) AS latest_title, MAX(visited_at) AS latest, COUNT(*) AS visits "
        "FROM history ");
    const bool filtering = !m_filter.trimmed().isEmpty();
    if (filtering)
        sql += QStringLiteral("WHERE url LIKE :pattern OR title LIKE :pattern ");
    sql += QStringLiteral("GROUP BY url ORDER BY latest DESC LIMIT 200");

    QSqlQuery query(m_database->handle());
    query.prepare(sql);
    if (filtering)
        query.bindValue(QStringLiteral(":pattern"),
                        QStringLiteral("%%1%").arg(m_filter.trimmed()));

    QVector<Item> items;
    if (query.exec()) {
        while (query.next()) {
            Item item;
            item.url = QUrl(query.value(0).toString());
            item.title = query.value(1).toString();
            item.visitedAt = query.value(2).toLongLong();
            item.visits = query.value(3).toInt();
            if (item.url.isValid())
                items.append(item);
        }
    } else {
        emit errorOccurred(QStringLiteral("Cannot read history: %1")
                               .arg(query.lastError().text()));
    }

    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    emit countChanged();
    emit changed();
}

QVariantList HistoryService::recent(int limit) const
{
    QVariantList result;
    const int count = qMin(limit, static_cast<int>(m_items.size()));
    for (int i = 0; i < count; ++i) {
        const Item &item = m_items.at(i);
        result.append(QVariantMap{
            {QStringLiteral("url"), item.url},
            {QStringLiteral("title"), displayTitle(item)},
            {QStringLiteral("domain"), domainOf(item.url)},
            {QStringLiteral("initial"), initialOf(item.title, item.url)},
            {QStringLiteral("visitedAt"), item.visitedAt},
        });
    }
    return result;
}

QVariantList HistoryService::search(const QString &text, int limit) const
{
    QVariantList result;
    if (!m_database || !m_database->isOpen() || text.trimmed().isEmpty())
        return result;

    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral(
        "SELECT url, MAX(title) AS latest_title, MAX(visited_at) AS latest "
        "FROM history "
        "WHERE url LIKE :pattern OR title LIKE :pattern "
        "GROUP BY url ORDER BY latest DESC LIMIT :limit"));
    query.bindValue(QStringLiteral(":pattern"), QStringLiteral("%%1%").arg(text.trimmed()));
    query.bindValue(QStringLiteral(":limit"), limit);
    if (!query.exec())
        return result;

    while (query.next()) {
        const QUrl url(query.value(0).toString());
        const QString title = query.value(1).toString();
        if (!url.isValid())
            continue;
        result.append(QVariantMap{
            {QStringLiteral("url"), url},
            {QStringLiteral("title"),
             title.trimmed().isEmpty() ? url.host() : title.trimmed()},
            {QStringLiteral("domain"), domainOf(url)},
            {QStringLiteral("initial"), initialOf(title, url)},
            {QStringLiteral("visitedAt"), query.value(2).toLongLong()},
        });
    }
    return result;
}

bool HistoryService::remove(const QUrl &url)
{
    if (!m_database || !m_database->isOpen())
        return false;
    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral("DELETE FROM history WHERE url = :url"));
    query.bindValue(QStringLiteral(":url"), url.toString(QUrl::FullyEncoded));
    if (!query.exec()) {
        emit errorOccurred(QStringLiteral("Cannot remove history entry: %1")
                               .arg(query.lastError().text()));
        return false;
    }
    refresh();
    return true;
}

void HistoryService::clear()
{
    if (!m_database || !m_database->isOpen())
        return;
    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral("DELETE FROM history"))) {
        emit errorOccurred(QStringLiteral("Cannot clear history: %1")
                               .arg(query.lastError().text()));
        return;
    }
    refresh();
}

} // namespace Kestrel
