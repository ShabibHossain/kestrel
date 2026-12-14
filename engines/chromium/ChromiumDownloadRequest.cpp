#include "engines/chromium/ChromiumDownloadRequest.h"

#include <QWebEngineDownloadRequest>

namespace Kestrel {

ChromiumDownloadRequest::ChromiumDownloadRequest(QWebEngineDownloadRequest *download,
                                                 QObject *parent)
    : EngineDownloadRequest(parent)
    , m_download(download)
{
    if (!m_download)
        return;

    connect(m_download, &QWebEngineDownloadRequest::totalBytesChanged,
            this, &EngineDownloadRequest::totalBytesChanged);
    connect(m_download, &QWebEngineDownloadRequest::receivedBytesChanged,
            this, &EngineDownloadRequest::receivedBytesChanged);
    connect(m_download, &QWebEngineDownloadRequest::interruptReasonChanged,
            this, &EngineDownloadRequest::interruptReasonChanged);
    connect(m_download, &QWebEngineDownloadRequest::stateChanged, this, [this]() {
        emit stateChanged();
        if (isFinished())
            emit finished();
    });
}

ChromiumDownloadRequest::~ChromiumDownloadRequest()
{
    if (m_download && !isFinished())
        m_download->cancel();
}

QUrl ChromiumDownloadRequest::url() const
{
    return m_download ? m_download->url() : QUrl();
}

QString ChromiumDownloadRequest::suggestedFileName() const
{
    return m_download ? m_download->downloadFileName() : QString();
}

QString ChromiumDownloadRequest::mimeType() const
{
    return m_download ? m_download->mimeType() : QString();
}

qint64 ChromiumDownloadRequest::totalBytes() const
{
    return m_download ? m_download->totalBytes() : 0;
}

qint64 ChromiumDownloadRequest::receivedBytes() const
{
    return m_download ? m_download->receivedBytes() : 0;
}

int ChromiumDownloadRequest::state() const
{
    if (!m_download)
        return Cancelled;
    switch (m_download->state()) {
    case QWebEngineDownloadRequest::DownloadRequested:
        return Requested;
    case QWebEngineDownloadRequest::DownloadInProgress:
        return InProgress;
    case QWebEngineDownloadRequest::DownloadCompleted:
        return Completed;
    case QWebEngineDownloadRequest::DownloadCancelled:
        return Cancelled;
    case QWebEngineDownloadRequest::DownloadInterrupted:
        return Interrupted;
    }
    return Interrupted;
}

QString ChromiumDownloadRequest::interruptReason() const
{
    return m_download ? m_download->interruptReasonString() : QString();
}

bool ChromiumDownloadRequest::isFinished() const
{
    const int stateValue = state();
    return stateValue == Completed || stateValue == Cancelled || stateValue == Interrupted;
}

bool ChromiumDownloadRequest::acceptToDirectory(const QString &directory,
                                                const QString &fileName)
{
    if (!m_download || m_download->state() != QWebEngineDownloadRequest::DownloadRequested)
        return false;
    m_download->setDownloadDirectory(directory);
    m_download->setDownloadFileName(fileName);
    m_download->accept();
    return true;
}

void ChromiumDownloadRequest::cancel()
{
    if (m_download)
        m_download->cancel();
}

} // namespace Kestrel
