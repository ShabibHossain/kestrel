#include "services/downloads/DownloadService.h"

#include "core/storage/Database.h"
#include "engines/api/EngineDownloadRequest.h"
#include "services/settings/SettingsService.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUrl>

namespace Kestrel {

DownloadService::DownloadService(Database *database, SettingsService *settings,
                                 QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
    , m_settings(settings)
{
    refresh();
}

int DownloadService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant DownloadService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case FileNameRole:
        return item.fileName;
    case UrlRole:
        return QUrl(item.url);
    case StateRole:
        return item.state;
    case ProgressRole:
        if (item.totalBytes <= 0)
            return item.state == Completed ? 1.0 : 0.0;
        return qBound(0.0, static_cast<double>(item.receivedBytes)
                               / static_cast<double>(item.totalBytes), 1.0);
    case ReceivedRole:
        return item.receivedBytes;
    case TotalRole:
        return item.totalBytes;
    case FilePathRole:
        return item.filePath;
    case InterruptReasonRole:
        return item.interruptReason;
    case FinishedRole:
        return item.state == Completed || item.state == Cancelled
            || item.state == Interrupted;
    case StartedAtRole:
        return item.startedAt;
    default:
        return {};
    }
}

QHash<int, QByteArray> DownloadService::roleNames() const
{
    return {
        {FileNameRole, "fileName"},
        {UrlRole, "url"},
        {StateRole, "state"},
        {ProgressRole, "progress"},
        {ReceivedRole, "receivedBytes"},
        {TotalRole, "totalBytes"},
        {FilePathRole, "filePath"},
        {InterruptReasonRole, "interruptReason"},
        {FinishedRole, "finished"},
        {StartedAtRole, "startedAt"},
    };
}

int DownloadService::activeCount() const
{
    int count = 0;
    for (const Item &item : m_items) {
        if (item.state == Requested || item.state == InProgress)
            ++count;
    }
    return count;
}

QString DownloadService::downloadDirectory() const
{
    QString configured = m_settings
        ? m_settings->value(QStringLiteral("downloadDirectory")).toString()
        : QString();
    if (configured.startsWith(QStringLiteral("file:"))) {
        const QUrl local(configured);
        if (local.isLocalFile())
            configured = local.toLocalFile();
    }
    if (configured.isEmpty())
        configured = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (configured.isEmpty())
        configured = QDir::homePath();
    configured = QDir::cleanPath(QDir(configured).absolutePath());
    QDir().mkpath(configured);
    return configured;
}

QString DownloadService::sanitizedFileName(const QString &suggested)
{
    QString name = QFileInfo(suggested).fileName().trimmed();
    name.remove(QRegularExpression(QStringLiteral("[\\x00-\\x1f]")));
    static const QRegularExpression invalid(
        QStringLiteral("[\\\\/:*?\"<>|]"));
    name.replace(invalid, QStringLiteral("_"));
    name = name.trimmed();
    if (name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral(".."))
        name = QStringLiteral("download");
    if (name.size() > 180) {
        const QFileInfo info(name);
        const QString suffix = info.suffix();
        const int keep = 180 - (suffix.isEmpty() ? 0 : suffix.size() + 1);
        name = name.left(qMax(1, keep)) + (suffix.isEmpty() ? QString() : QStringLiteral(".") + suffix);
    }
    return name;
}

QString DownloadService::uniquePath(const QString &directory, const QString &fileName)
{
    const QDir dir(directory);
    QString candidate = dir.filePath(fileName);
    if (!QFileInfo::exists(candidate))
        return candidate;

    const QFileInfo info(fileName);
    const QString base = info.completeBaseName();
    const QString suffix = info.suffix();
    for (int i = 1; i < 10000; ++i) {
        const QString name = suffix.isEmpty()
            ? QStringLiteral("%1 (%2)").arg(base).arg(i)
            : QStringLiteral("%1 (%2).%3").arg(base).arg(i).arg(suffix);
        candidate = dir.filePath(name);
        if (!QFileInfo::exists(candidate))
            return candidate;
    }
    return dir.filePath(QStringLiteral("%1-%2").arg(QDateTime::currentMSecsSinceEpoch())
                            .arg(fileName));
}

void DownloadService::handleDownload(EngineDownloadRequest *request)
{
    if (!request) {
        emit errorOccurred(QStringLiteral("Invalid download request"));
        return;
    }
    request->setParent(this);

    const QString directory = downloadDirectory();
    const QString fileName = sanitizedFileName(request->suggestedFileName());
    const QString path = uniquePath(directory, fileName);

    if (!request->acceptToDirectory(directory, QFileInfo(path).fileName())) {
        emit errorOccurred(QStringLiteral("The engine rejected the download destination"));
        request->deleteLater();
        return;
    }

    Item item;
    item.url = request->url().toString();
    item.fileName = QFileInfo(path).fileName();
    item.filePath = path;
    item.mimeType = request->mimeType();
    item.totalBytes = request->totalBytes();
    item.receivedBytes = request->receivedBytes();
    item.state = request->state();
    item.startedAt = QDateTime::currentSecsSinceEpoch();
    item.request = request;

    QSqlQuery insert(m_database->handle());
    insert.prepare(QStringLiteral(
        "INSERT INTO downloads(url, file_path, file_name, mime_type, total_bytes, "
        "received_bytes, state, started_at) VALUES(:url, :path, :name, :mime, "
        ":total, :received, :state, :started)"));
    insert.bindValue(QStringLiteral(":url"), item.url);
    insert.bindValue(QStringLiteral(":path"), item.filePath);
    insert.bindValue(QStringLiteral(":name"), item.fileName);
    insert.bindValue(QStringLiteral(":mime"), item.mimeType);
    insert.bindValue(QStringLiteral(":total"), item.totalBytes);
    insert.bindValue(QStringLiteral(":received"), item.receivedBytes);
    insert.bindValue(QStringLiteral(":state"), item.state);
    insert.bindValue(QStringLiteral(":started"), item.startedAt);
    if (insert.exec()) {
        item.dbId = insert.lastInsertId().toLongLong();
    } else {
        emit errorOccurred(QStringLiteral("Cannot record download: %1")
                               .arg(insert.lastError().text()));
    }

    beginInsertRows({}, 0, 0);
    m_items.prepend(item);
    endInsertRows();
    emit countChanged();
    emit downloadStarted(item.fileName);

    connect(request, &EngineDownloadRequest::receivedBytesChanged, this,
            [this, request]() { updateFromRequest(request, false); });
    connect(request, &EngineDownloadRequest::totalBytesChanged, this,
            [this, request]() { updateFromRequest(request, false); });
    connect(request, &EngineDownloadRequest::stateChanged, this,
            [this, request]() { updateFromRequest(request, false); });
    connect(request, &EngineDownloadRequest::finished, this,
            [this, request]() { updateFromRequest(request, true); });
}

int DownloadService::rowForRequest(const EngineDownloadRequest *request) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).request == request)
            return i;
    }
    return -1;
}

void DownloadService::updateFromRequest(EngineDownloadRequest *request, bool finalize)
{
    const int row = rowForRequest(request);
    if (row < 0)
        return;

    Item &item = m_items[row];
    item.totalBytes = request->totalBytes();
    item.receivedBytes = request->receivedBytes();
    item.state = request->state();
    item.interruptReason = request->interruptReason();

    QSqlQuery update(m_database->handle());
    update.prepare(QStringLiteral(
        "UPDATE downloads SET total_bytes = :total, received_bytes = :received, "
        "state = :state, interrupt_reason = :reason WHERE id = :id"));
    update.bindValue(QStringLiteral(":total"), item.totalBytes);
    update.bindValue(QStringLiteral(":received"), item.receivedBytes);
    update.bindValue(QStringLiteral(":state"), item.state);
    update.bindValue(QStringLiteral(":reason"), item.interruptReason);
    update.bindValue(QStringLiteral(":id"), item.dbId);
    update.exec();

    const bool finished = item.state == Completed || item.state == Cancelled
        || item.state == Interrupted;
    if (finished && finalize) {
        item.finishedAt = QDateTime::currentSecsSinceEpoch();
        QSqlQuery finish(m_database->handle());
        finish.prepare(QStringLiteral(
            "UPDATE downloads SET finished_at = :finished WHERE id = :id"));
        finish.bindValue(QStringLiteral(":finished"), item.finishedAt);
        finish.bindValue(QStringLiteral(":id"), item.dbId);
        finish.exec();
        emit downloadFinished(item.fileName, item.state == Completed);
    }

    if (row < m_items.size()) {
        emit dataChanged(index(row), index(row));
        emit countChanged();
    }
}

void DownloadService::refresh()
{
    if (!m_database || !m_database->isOpen())
        return;

    QVector<Item> items;
    QSqlQuery query(m_database->handle());
    if (query.exec(QStringLiteral(
            "SELECT id, url, file_path, file_name, mime_type, total_bytes, "
            "received_bytes, state, started_at, IFNULL(finished_at, 0) "
            "FROM downloads ORDER BY started_at DESC, id DESC LIMIT 100"))) {
        while (query.next()) {
            Item item;
            item.dbId = query.value(0).toLongLong();
            item.url = query.value(1).toString();
            item.filePath = query.value(2).toString();
            item.fileName = query.value(3).toString();
            item.mimeType = query.value(4).toString();
            item.totalBytes = query.value(5).toLongLong();
            item.receivedBytes = query.value(6).toLongLong();
            item.state = query.value(7).toInt();
            item.startedAt = query.value(8).toLongLong();
            item.finishedAt = query.value(9).toLongLong();
            // Requests cannot be resumed across launches in 0.1.0; mark stale
            // in-progress entries as interrupted rather than pretending they
            // are active.
            if ((item.state == Requested || item.state == InProgress)
                && item.request.isNull()) {
                item.state = Interrupted;
                item.interruptReason = QStringLiteral("Browser closed before completion");
            }
            items.append(item);
        }
    }
    beginResetModel();
    m_items = std::move(items);
    endResetModel();
    emit countChanged();
}

void DownloadService::cancel(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    Item &item = m_items[row];
    if (!item.request)
        return;
    item.request->cancel();
}

void DownloadService::remove(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const Item &item = m_items.at(row);
    if (item.request && !item.request->isFinished())
        item.request->cancel();

    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral("DELETE FROM downloads WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), item.dbId);
    query.exec();

    if (item.request)
        item.request->deleteLater();

    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

void DownloadService::clearCompleted()
{
    for (int i = m_items.size() - 1; i >= 0; --i) {
        const Item &item = m_items.at(i);
        if (item.state == Completed || item.state == Cancelled
            || item.state == Interrupted) {
            remove(i);
        }
    }
}

void DownloadService::openFile(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const QString path = m_items.at(row).filePath;
    if (!QFileInfo::exists(path)) {
        emit errorOccurred(QStringLiteral("File no longer exists: %1").arg(path));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void DownloadService::revealFile(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const QString path = m_items.at(row).filePath;
    const QString directory = QFileInfo(path).absolutePath();
    if (!QDir(directory).exists()) {
        emit errorOccurred(QStringLiteral("Folder no longer exists: %1").arg(directory));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
}

void DownloadService::openDirectory() const
{
    const QString directory = downloadDirectory();
    if (QDir(directory).exists())
        QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
}

} // namespace Kestrel
