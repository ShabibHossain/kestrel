#include "services/bookmarks/BookmarkService.h"

#include "core/storage/Database.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QUrl>

namespace Kestrel {

namespace {
QString domainOf(const QUrl &url)
{
    const QString host = url.host();
    return host.startsWith(QStringLiteral("www.")) ? host.mid(4) : host;
}
} // namespace

BookmarkService::BookmarkService(Database *database, QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
{
    refresh();
}

int BookmarkService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant BookmarkService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case IdRole:
        return item.id;
    case UrlRole:
        return item.url;
    case TitleRole:
        return displayTitle(item);
    case FolderRole:
        return item.folder;
    case CreatedAtRole:
        return item.createdAt;
    case DomainRole:
        return domainOf(item.url);
    case InitialRole: {
        const QString title = displayTitle(item);
        return title.isEmpty() ? QStringLiteral("?") : title.left(1).toUpper();
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> BookmarkService::roleNames() const
{
    return {
        {IdRole, "bookmarkId"},
        {UrlRole, "url"},
        {TitleRole, "title"},
        {FolderRole, "folder"},
        {CreatedAtRole, "createdAt"},
        {DomainRole, "domain"},
        {InitialRole, "initial"},
    };
}

QString BookmarkService::displayTitle(const Item &item) const
{
    if (!item.title.trimmed().isEmpty())
        return item.title.trimmed();
    return item.url.host().isEmpty() ? item.url.toString() : item.url.host();
}

void BookmarkService::refresh()
{
    if (!m_database || !m_database->isOpen())
        return;

    QVector<Item> items;
    QSqlQuery query(m_database->handle());
    if (query.exec(QStringLiteral(
            "SELECT id, url, title, folder, created_at FROM bookmarks "
            "ORDER BY position ASC, created_at DESC, id ASC"))) {
        while (query.next()) {
            Item item;
            item.id = query.value(0).toLongLong();
            item.url = QUrl(query.value(1).toString());
            item.title = query.value(2).toString();
            item.folder = query.value(3).toString();
            item.createdAt = query.value(4).toLongLong();
            if (item.url.isValid())
                items.append(item);
        }
    } else {
        emit errorOccurred(QStringLiteral("Cannot read bookmarks: %1")
                               .arg(query.lastError().text()));
    }

    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    emit countChanged();
    emit changed();
}

bool BookmarkService::add(const QUrl &url, const QString &title)
{
    return addBookmark(url, title);
}

bool BookmarkService::addBookmark(const QUrl &url, const QString &title)
{
    if (!m_database || !m_database->isOpen() || !url.isValid() || url.isEmpty())
        return false;
    if (isBookmarked(url))
        return true;

    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral(
        "INSERT INTO bookmarks(url, title, folder, created_at, position) "
        "VALUES(:url, :title, '', :created, :position)"));
    query.bindValue(QStringLiteral(":url"), url.toString(QUrl::FullyEncoded));
    query.bindValue(QStringLiteral(":title"), title.trimmed());
    query.bindValue(QStringLiteral(":created"), QDateTime::currentSecsSinceEpoch());
    query.bindValue(QStringLiteral(":position"), count());
    if (!query.exec()) {
        emit errorOccurred(QStringLiteral("Cannot add bookmark: %1")
                               .arg(query.lastError().text()));
        return false;
    }
    refresh();
    return true;
}

bool BookmarkService::remove(const QUrl &url)
{
    return removeBookmark(url);
}

bool BookmarkService::removeBookmark(const QUrl &url)
{
    if (!m_database || !m_database->isOpen())
        return false;
    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral("DELETE FROM bookmarks WHERE url = :url"));
    query.bindValue(QStringLiteral(":url"), url.toString(QUrl::FullyEncoded));
    if (!query.exec()) {
        emit errorOccurred(QStringLiteral("Cannot remove bookmark: %1")
                               .arg(query.lastError().text()));
        return false;
    }
    refresh();
    return true;
}

bool BookmarkService::toggle(const QUrl &url, const QString &title)
{
    if (isBookmarked(url))
        return removeBookmark(url);
    return addBookmark(url, title);
}

bool BookmarkService::isBookmarked(const QUrl &url) const
{
    if (!url.isValid())
        return false;
    const QString encoded = url.toString(QUrl::FullyEncoded);
    for (const Item &item : m_items) {
        if (item.url.toString(QUrl::FullyEncoded) == encoded)
            return true;
    }
    return false;
}

QVariantMap BookmarkService::get(int row) const
{
    if (row < 0 || row >= m_items.size())
        return {};
    const Item &item = m_items.at(row);
    return {
        {QStringLiteral("url"), item.url},
        {QStringLiteral("title"), displayTitle(item)},
        {QStringLiteral("folder"), item.folder},
        {QStringLiteral("createdAt"), item.createdAt},
    };
}

QVariantList BookmarkService::recent(int limit) const
{
    QVariantList result;
    const int count = qMin(limit, static_cast<int>(m_items.size()));
    for (int i = 0; i < count; ++i) {
        const Item &item = m_items.at(i);
        result.append(QVariantMap{
            {QStringLiteral("url"), item.url},
            {QStringLiteral("title"), displayTitle(item)},
            {QStringLiteral("domain"), domainOf(item.url)},
            {QStringLiteral("initial"),
             displayTitle(item).isEmpty() ? QStringLiteral("?")
                                           : displayTitle(item).left(1).toUpper()},
        });
    }
    return result;
}

QVariantList BookmarkService::search(const QString &text, int limit) const
{
    QVariantList result;
    const QString needle = text.trimmed();
    if (needle.isEmpty())
        return recent(limit);
    for (const Item &item : m_items) {
        if (result.size() >= limit)
            break;
        const QString title = displayTitle(item);
        if (!title.contains(needle, Qt::CaseInsensitive)
            && !item.url.toString().contains(needle, Qt::CaseInsensitive)) {
            continue;
        }
        result.append(QVariantMap{
            {QStringLiteral("url"), item.url},
            {QStringLiteral("title"), title},
            {QStringLiteral("domain"), domainOf(item.url)},
            {QStringLiteral("initial"),
             title.isEmpty() ? QStringLiteral("?") : title.left(1).toUpper()},
        });
    }
    return result;
}

} // namespace Kestrel
