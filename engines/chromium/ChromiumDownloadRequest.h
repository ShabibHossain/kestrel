#pragma once

#include "engines/api/EngineDownloadRequest.h"

#include <QPointer>

class QWebEngineDownloadRequest;

namespace Kestrel {

/** Adapts Qt WebEngine's download request to the engine-neutral contract. */
class ChromiumDownloadRequest : public EngineDownloadRequest
{
    Q_OBJECT

public:
    explicit ChromiumDownloadRequest(QWebEngineDownloadRequest *download,
                                     QObject *parent = nullptr);
    ~ChromiumDownloadRequest() override;

    QUrl url() const override;
    QString suggestedFileName() const override;
    QString mimeType() const override;
    qint64 totalBytes() const override;
    qint64 receivedBytes() const override;
    int state() const override;
    QString interruptReason() const override;
    bool isFinished() const override;

    bool acceptToDirectory(const QString &directory,
                           const QString &fileName) override;
    void cancel() override;

private:
    QPointer<QWebEngineDownloadRequest> m_download;
};

} // namespace Kestrel
