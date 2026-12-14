#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

namespace Kestrel {

/**
 * Engine-neutral handle for an in-progress download.
 *
 * The concrete engine owns the underlying network object. Kestrel's download
 * service reparents the handle to itself and uses only this contract, so the
 * service has no dependency on Qt WebEngine. Handles emit progress; the
 * service decides the destination and accepts or cancels.
 */
class EngineDownloadRequest : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl url READ url CONSTANT)
    Q_PROPERTY(QString suggestedFileName READ suggestedFileName CONSTANT)
    Q_PROPERTY(QString mimeType READ mimeType CONSTANT)
    Q_PROPERTY(qint64 totalBytes READ totalBytes NOTIFY totalBytesChanged)
    Q_PROPERTY(qint64 receivedBytes READ receivedBytes NOTIFY receivedBytesChanged)
    Q_PROPERTY(int state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString interruptReason READ interruptReason NOTIFY interruptReasonChanged)

public:
    enum State {
        Requested = 0,
        InProgress = 1,
        Completed = 2,
        Cancelled = 3,
        Interrupted = 4,
    };
    Q_ENUM(State)

    explicit EngineDownloadRequest(QObject *parent = nullptr);
    ~EngineDownloadRequest() override;

    virtual QUrl url() const = 0;
    virtual QString suggestedFileName() const = 0;
    virtual QString mimeType() const = 0;
    virtual qint64 totalBytes() const = 0;
    virtual qint64 receivedBytes() const = 0;
    virtual int state() const = 0;
    virtual QString interruptReason() const = 0;
    virtual bool isFinished() const = 0;

    /**
     * Confine the download to a directory and file name chosen by Kestrel.
     * Implementations must not accept path traversal.
     */
    virtual bool acceptToDirectory(const QString &directory,
                                   const QString &fileName) = 0;
    virtual void cancel() = 0;

signals:
    void totalBytesChanged();
    void receivedBytesChanged();
    void stateChanged();
    void interruptReasonChanged();
    void finished();
};

} // namespace Kestrel
