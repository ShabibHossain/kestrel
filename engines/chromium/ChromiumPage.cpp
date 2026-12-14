#include "engines/chromium/ChromiumPage.h"

#include "engines/chromium/ChromiumDownloadRequest.h"
#include "engines/chromium/ChromiumPermissionRequest.h"

#include <QDebug>
#include <QMetaObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QVariant>
#include <QWebEngineDownloadRequest>
#include <QWebEnginePermission>

#include <cstdio>

namespace Kestrel {

ChromiumPage::ChromiumPage(ChromiumEngine *engine, QQmlEngine *qmlEngine,
                           QObject *profile, QObject *parent)
    : IBrowserPage(parent)
{
    Q_UNUSED(engine);
    if (!qmlEngine || !profile) {
        failCreation(QStringLiteral("Chromium page requires a QML engine and profile"));
        return;
    }

    QQmlComponent component(qmlEngine,
                            QUrl(QStringLiteral("qrc:/engines/chromium/qml/ChromiumView.qml")));
    if (component.isError()) {
        failCreation(component.errorString());
        return;
    }

    QVariantMap initialProperties;
    initialProperties.insert(QStringLiteral("controller"),
                             QVariant::fromValue(static_cast<QObject *>(this)));
    initialProperties.insert(QStringLiteral("engineProfile"),
                             QVariant::fromValue(profile));
    QObject *object = component.createWithInitialProperties(initialProperties);
    if (!object) {
        failCreation(QStringLiteral("ChromiumView.qml did not create an item"));
        return;
    }

    m_view = qobject_cast<QQuickItem *>(object);
    if (!m_view) {
        object->deleteLater();
        failCreation(QStringLiteral("ChromiumView.qml root is not a QQuickItem"));
        return;
    }

    // The engine page owns the QML item for its lifetime. The shell reparents
    // it visually through EngineViewHost; QObject ownership stays here.
    m_view->setParent(this);
    m_created = true;
}

ChromiumPage::~ChromiumPage()
{
    clearPendingScripts(QStringLiteral("Page closed"));
}

void ChromiumPage::failCreation(const QString &error)
{
    m_creationError = error;
    m_created = false;
    std::fprintf(stderr, "Kestrel: Chromium page creation failed: %s\n",
                 error.toLocal8Bit().constData());
    std::fflush(stderr);
    qCritical().noquote() << "Kestrel Chromium page creation failed:" << error;
}

void ChromiumPage::clearPendingScripts(const QString &error)
{
    const auto callbacks = m_pendingScripts;
    m_pendingScripts.clear();
    for (const ScriptCallback &callback : callbacks) {
        if (callback)
            callback(QVariant(), error);
    }
}

void ChromiumPage::navigate(const QUrl &url)
{
    if (!m_view) {
        emit loadFinished(false, m_creationError);
        return;
    }
    const bool invoked = QMetaObject::invokeMethod(
        m_view, "navigateTo", Q_ARG(QVariant, QVariant::fromValue(url)));
    if (!invoked) {
        std::fprintf(stderr, "Kestrel: Chromium bridge rejected navigation to %s\n",
                     url.toString().toLocal8Bit().constData());
        std::fflush(stderr);
        emit loadFinished(false, QStringLiteral("Engine bridge rejected navigation"));
    }
}

void ChromiumPage::goBack()
{
    if (m_view)
        QMetaObject::invokeMethod(m_view, "goBack");
}

void ChromiumPage::goForward()
{
    if (m_view)
        QMetaObject::invokeMethod(m_view, "goForward");
}

void ChromiumPage::reload()
{
    if (m_view)
        QMetaObject::invokeMethod(m_view, "reloadPage");
}

void ChromiumPage::stop()
{
    if (m_view)
        QMetaObject::invokeMethod(m_view, "stopLoading");
}

void ChromiumPage::setZoomFactor(double factor)
{
    const double clamped = qBound(0.25, factor, 5.0);
    if (qFuzzyCompare(clamped, m_zoomFactor))
        return;
    m_zoomFactor = clamped;
    if (m_view)
        QMetaObject::invokeMethod(m_view, "setZoom",
                                  Q_ARG(QVariant, QVariant::fromValue(clamped)));
    emit zoomFactorChanged(m_zoomFactor);
}

void ChromiumPage::runJavaScript(const QString &script, ScriptCallback callback)
{
    if (!m_view) {
        if (callback)
            callback(QVariant(), m_creationError);
        return;
    }
    if (m_pendingScripts.size() > 256) {
        if (callback)
            callback(QVariant(), QStringLiteral("Too many pending scripts"));
        return;
    }
    const int requestId = m_nextScriptId++;
    m_pendingScripts.insert(requestId, std::move(callback));
    const bool invoked = QMetaObject::invokeMethod(
        m_view, "executeScript", Q_ARG(QVariant, QVariant::fromValue(script)),
        Q_ARG(QVariant, QVariant::fromValue(requestId)));
    if (!invoked) {
        auto it = m_pendingScripts.find(requestId);
        if (it != m_pendingScripts.end()) {
            ScriptCallback cb = it.value();
            m_pendingScripts.erase(it);
            if (cb)
                cb(QVariant(), QStringLiteral("Engine bridge rejected script"));
        }
    }
}

bool ChromiumPage::acceptWindowRequest(QObject *request)
{
    if (!m_view || !request)
        return false;
    QVariant result;
    const bool invoked = QMetaObject::invokeMethod(
        m_view, "adoptWindowRequest", Q_RETURN_ARG(QVariant, result),
        Q_ARG(QVariant, QVariant::fromValue(request)));
    return invoked && result.toBool();
}

void ChromiumPage::focusView()
{
    if (m_view)
        QMetaObject::invokeMethod(m_view, "takeFocus");
}

void ChromiumPage::detachView()
{
    if (!m_view)
        return;
    // The QML host takes visual ownership when the page is mounted. Restore
    // ownership to this page before the tab (and page) is destroyed.
    m_view->setParentItem(nullptr);
    m_view->setParent(this);
}

void ChromiumPage::reportUrlChanged(const QUrl &url)
{
    if (m_url == url)
        return;
    m_url = url;
    emit urlChanged(m_url);
}

void ChromiumPage::reportTitleChanged(const QString &title)
{
    if (m_title == title)
        return;
    m_title = title;
    emit titleChanged(m_title);
}

void ChromiumPage::reportIconChanged(const QUrl &icon)
{
    if (m_icon == icon)
        return;
    m_icon = icon;
    emit iconChanged(m_icon);
}

void ChromiumPage::reportLoadStarted()
{
    m_loading = true;
    m_progress = 0;
    emit loadingChanged(true);
    emit loadProgressChanged(0);
}

void ChromiumPage::reportLoadFinished(bool ok, const QString &error)
{
    m_loading = false;
    if (ok) {
        m_progress = 100;
        emit loadProgressChanged(100);
    }
    emit loadingChanged(false);
    emit loadFinished(ok, error);
}

void ChromiumPage::reportLoadStopped()
{
    m_loading = false;
    emit loadingChanged(false);
}

void ChromiumPage::reportProgress(int progress)
{
    const int clamped = qBound(0, progress, 100);
    if (m_progress == clamped)
        return;
    m_progress = clamped;
    emit loadProgressChanged(m_progress);
}

void ChromiumPage::reportNavigationState(bool canGoBack, bool canGoForward)
{
    if (m_canGoBack != canGoBack) {
        m_canGoBack = canGoBack;
        emit canGoBackChanged(m_canGoBack);
    }
    if (m_canGoForward != canGoForward) {
        m_canGoForward = canGoForward;
        emit canGoForwardChanged(m_canGoForward);
    }
}

void ChromiumPage::reportZoomFactor(double factor)
{
    const double clamped = qBound(0.25, factor, 5.0);
    if (qFuzzyCompare(m_zoomFactor, clamped))
        return;
    m_zoomFactor = clamped;
    emit zoomFactorChanged(m_zoomFactor);
}

void ChromiumPage::reportDownload(QObject *download)
{
    auto *request = qobject_cast<QWebEngineDownloadRequest *>(download);
    if (!request) {
        qWarning() << "Kestrel: unexpected download object";
        if (download)
            download->deleteLater();
        return;
    }
    auto *wrapper = new ChromiumDownloadRequest(request, this);
    emit downloadRequested(wrapper);
}

void ChromiumPage::reportPermission(const QVariant &permission)
{
    const QWebEnginePermission value = permission.value<QWebEnginePermission>();
    if (!value.isValid()) {
        qWarning() << "Kestrel: invalid WebEngine permission request";
        return;
    }
    auto *request = new ChromiumPermissionRequest(value, this);
    emit permissionRequested(request);
}

void ChromiumPage::reportNewWindow(QObject *request, const QUrl &url, bool background)
{
    emit newWindowRequested(request, url, background);
}

void ChromiumPage::reportContextMenu(QObject *request)
{
    emit contextMenuRequested(request);
}

void ChromiumPage::reportFullScreen(bool fullScreen)
{
    emit fullScreenChanged(fullScreen);
}

void ChromiumPage::reportAudioState(bool audible, bool muted)
{
    emit audibleChanged(audible, muted);
}

void ChromiumPage::reportRenderTerminated(int status, int exitCode)
{
    QString reason;
    switch (status) {
    case 0:
        reason = QStringLiteral("normal");
        break;
    case 1:
        reason = QStringLiteral("abnormal");
        break;
    case 2:
        reason = QStringLiteral("crashed");
        break;
    case 3:
        reason = QStringLiteral("killed");
        break;
    default:
        reason = QStringLiteral("unknown");
        break;
    }
    emit renderProcessTerminated(reason, exitCode);
}

void ChromiumPage::reportLinkHovered(const QUrl &url)
{
    emit linkHovered(url);
}

void ChromiumPage::reportScriptResult(int requestId, const QVariant &value,
                                      const QString &error)
{
    auto it = m_pendingScripts.find(requestId);
    if (it == m_pendingScripts.end())
        return;
    ScriptCallback callback = it.value();
    m_pendingScripts.erase(it);
    if (callback)
        callback(value, error);
}

} // namespace Kestrel
