#pragma once

#include <QAbstractListModel>
#include <QUrl>
#include <QVector>

namespace Kestrel {

class Database;

/**
 * Recent history grouped by URL. Visits are recorded individually but the
 * library view and suggestions show one row per URL with its latest title and
 * visit time.
 */
class HistoryService : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        UrlRole = Qt::UserRole + 1,
        TitleRole,
        DomainRole,
        InitialRole,
        VisitedAtRole,
        VisitCountRole,
    };
    Q_ENUM(Roles)

    explicit HistoryService(Database *database, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString filter() const { return m_filter; }
    void setFilter(const QString &filter);

    int count() const { return static_cast<int>(m_items.size()); }

    bool addVisit(const QUrl &url, const QString &title);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantList recent(int limit) const;
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 8) const;
    Q_INVOKABLE bool remove(const QUrl &url);
    Q_INVOKABLE void clear();

signals:
    void filterChanged();
    void countChanged();
    void changed();
    void errorOccurred(const QString &message);

private:
    struct Item {
        QUrl url;
        QString title;
        qint64 visitedAt = 0;
        int visits = 0;
    };

    QString displayTitle(const Item &item) const;
    Database *m_database = nullptr;
    QVector<Item> m_items;
    QString m_filter;
};

} // namespace Kestrel
