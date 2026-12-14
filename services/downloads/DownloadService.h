#pragma once

#include "engines/api/EngineDownloadRequest.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QUrl>
#include <QVector>

namespace Kestrel {

class Database;
class SettingsService;

/**
 * Downloads are engine-neutral and confined to the configured directory.
 * File names are sanitized, collisions are resolved, and the model persists
 * both active and completed transfers.
 */
class DownloadService : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY countChanged)

public:
    enum Roles {
        FileNameRole = Qt::UserRole + 1,
        UrlRole,
        StateRole,
        ProgressRole,
        ReceivedRole,
        TotalRole,
        FilePathRole,
        InterruptReasonRole,
        FinishedRole,
        StartedAtRole,
    };
    Q_ENUM(Roles)

    enum State {
        Requested = 0,
        InProgress = 1,
        Completed = 2,
        Cancelled = 3,
        Interrupted = 4,
    };
    Q_ENUM(State)

    explicit DownloadService(Database *database, SettingsService *settings,
                             QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_items.size()); }
    int activeCount() const;

    void handleDownload(EngineDownloadRequest *request);
    Q_INVOKABLE void cancel(int row);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clearCompleted();
    Q_INVOKABLE void openFile(int row);
    Q_INVOKABLE void revealFile(int row);
    Q_INVOKABLE void openDirectory() const;
    Q_INVOKABLE void refresh();

    Q_INVOKABLE QString downloadDirectory() const;

signals:
    void countChanged();
    void downloadStarted(const QString &fileName);
    void downloadFinished(const QString &fileName, bool ok);
    void errorOccurred(const QString &message);

private:
    struct Item {
        qint64 dbId = 0;
        QString url;
        QString fileName;
        QString filePath;
        QString mimeType;
        QString interruptReason;
        qint64 totalBytes = 0;
        qint64 receivedBytes = 0;
        int state = Requested;
        qint64 startedAt = 0;
        qint64 finishedAt = 0;
        QPointer<EngineDownloadRequest> request;
    };

    int rowForRequest(const EngineDownloadRequest *request) const;
    void updateFromRequest(EngineDownloadRequest *request, bool finalize);
    static QString sanitizedFileName(const QString &suggested);
    static QString uniquePath(const QString &directory, const QString &fileName);

    Database *m_database = nullptr;
    SettingsService *m_settings = nullptr;
    QVector<Item> m_items;
};

} // namespace Kestrel
