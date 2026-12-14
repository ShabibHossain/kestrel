#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QUrl>
#include <QVector>

namespace Kestrel {

class Database;

/**
 * Bookmark list model + mutation API. One bookmark per URL.
 * Reloads are deliberate: bookmark sets are small and correctness beats
 * incremental bookkeeping at this stage.
 */
class BookmarkService : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        UrlRole,
        TitleRole,
        FolderRole,
        CreatedAtRole,
        DomainRole,
        InitialRole,
    };
    Q_ENUM(Roles)

    explicit BookmarkService(Database *database, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_items.size()); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool add(const QUrl &url, const QString &title);
    Q_INVOKABLE bool remove(const QUrl &url);
    Q_INVOKABLE bool toggle(const QUrl &url, const QString &title);
    Q_INVOKABLE bool isBookmarked(const QUrl &url) const;
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE QVariantList recent(int limit) const;
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 50) const;

    bool addBookmark(const QUrl &url, const QString &title);
    bool removeBookmark(const QUrl &url);

signals:
    void countChanged();
    void changed();
    void errorOccurred(const QString &message);

private:
    struct Item {
        qint64 id = 0;
        QUrl url;
        QString title;
        QString folder;
        qint64 createdAt = 0;
    };

    QString displayTitle(const Item &item) const;
    Database *m_database = nullptr;
    QVector<Item> m_items;
};

} // namespace Kestrel
