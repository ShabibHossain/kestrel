#pragma once

#include "engines/api/IBrowserPage.h"

#include <QHash>
#include <QPointer>
#include <QString>
#include <QUrl>

class QQmlEngine;
class QWebEngineDownloadRequest;

namespace Kestrel {

class ChromiumEngine;

/**
 * One tab's Chromium page.
 *
 * ChromiumPage creates a ChromiumView.qml bridge, then drives it through public
 * WebEngineView properties and JS functions. Incoming state is normalized into
 * IBrowserPage signals. The bridge item is the only WebEngine-aware object.
 */
class ChromiumPage : public IBrowserPage
{
    Q_OBJECT

public:
    ChromiumPage(ChromiumEngine *engine, QQmlEngine *qmlEngine, QObject *profile,
                 QObject *parent = nullptr);
    ~ChromiumPage() override;

    void navigate(const QUrl &url) override;
    void goBack() override;
    void goForward() override;
    void reload() override;
    void stop() override;

    QUrl url() const override { return m_url; }
    QString title() const override { return m_title; }
    QUrl iconUrl() const override { return m_icon; }
    bool isLoading() const override { return m_loading; }
    int loadProgress() const override { return m_progress; }
    bool canGoBack() const override { return m_canGoBack; }
    bool canGoForward() const override { return m_canGoForward; }

    void setZoomFactor(double factor) override;
    double zoomFactor() const override { return m_zoomFactor; }

    void runJavaScript(const QString &script, ScriptCallback callback) override;
    QQuickItem *view() const override { return m_view.data(); }
    void focusView() override;
    void detachView() override;
    bool acceptWindowRequest(QObject *request) override;

    // Report slots called by ChromiumView.qml. Public for QML invocation.
    Q_INVOKABLE void reportUrlChanged(const QUrl &url);
    Q_INVOKABLE void reportTitleChanged(const QString &title);
    Q_INVOKABLE void reportIconChanged(const QUrl &icon);
    Q_INVOKABLE void reportLoadStarted();
    Q_INVOKABLE void reportLoadFinished(bool ok, const QString &error);
    Q_INVOKABLE void reportLoadStopped();
    Q_INVOKABLE void reportProgress(int progress);
    Q_INVOKABLE void reportNavigationState(bool canGoBack, bool canGoForward);
    Q_INVOKABLE void reportZoomFactor(double factor);
    Q_INVOKABLE void reportDownload(QObject *download);
    Q_INVOKABLE void reportPermission(const QVariant &permission);
    Q_INVOKABLE void reportNewWindow(QObject *request, const QUrl &url, bool background);
    Q_INVOKABLE void reportContextMenu(QObject *request);
    Q_INVOKABLE void reportFullScreen(bool fullScreen);
    Q_INVOKABLE void reportAudioState(bool audible, bool muted);
    Q_INVOKABLE void reportRenderTerminated(int status, int exitCode);
    Q_INVOKABLE void reportLinkHovered(const QUrl &url);
    Q_INVOKABLE void reportScriptResult(int requestId, const QVariant &value,
                                        const QString &error);

private:
    void failCreation(const QString &error);
    void clearPendingScripts(const QString &error);

    QPointer<QQuickItem> m_view;
    QUrl m_url;
    QString m_title;
    QUrl m_icon;
    bool m_loading = false;
    int m_progress = 0;
    bool m_canGoBack = false;
    bool m_canGoForward = false;
    double m_zoomFactor = 1.0;
    bool m_created = false;
    QString m_creationError;

    int m_nextScriptId = 1;
    QHash<int, ScriptCallback> m_pendingScripts;
};

} // namespace Kestrel
