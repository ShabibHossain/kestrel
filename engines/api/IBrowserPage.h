#pragma once

#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"

#include <QObject>
#include <QQuickItem>
#include <QString>
#include <QUrl>

#include <functional>

namespace Kestrel {

/**
 * Engine-neutral browser page.
 *
 * All state is normalized in C++ signals. Shell code never sees a
 * QWebEnginePage, QWebEngineView, or any engine-specific object.
 */
class IBrowserPage : public QObject
{
    Q_OBJECT

public:
    explicit IBrowserPage(QObject *parent = nullptr);
    ~IBrowserPage() override;

    virtual void navigate(const QUrl &url) = 0;
    virtual void goBack() = 0;
    virtual void goForward() = 0;
    virtual void reload() = 0;
    virtual void stop() = 0;

    virtual QUrl url() const = 0;
    virtual QString title() const = 0;
    virtual QUrl iconUrl() const = 0;
    virtual bool isLoading() const = 0;
    virtual int loadProgress() const = 0;
    virtual bool canGoBack() const = 0;
    virtual bool canGoForward() const = 0;

    virtual void setZoomFactor(double factor) = 0;
    virtual double zoomFactor() const = 0;

    /**
     * Execute JavaScript in the page's main world. The callback is delivered
     * on the main thread with the value converted to QVariant, or an error.
     * Engines without JavaScript must not call the callback.
     */
    using ScriptCallback = std::function<void(const QVariant &value, const QString &error)>;
    virtual void runJavaScript(const QString &script, ScriptCallback callback) = 0;

    /**
     * The QML item that renders this page. Stable for the page's lifetime.
     * The shell reparents it into a host item; it does not inspect its type.
     */
    virtual QQuickItem *view() const = 0;

    /** Give keyboard focus to the content view (called on tab activation). */
    virtual void focusView() {}

    /**
     * Detach the render item from the scene. The shell calls this before a tab
     * is destroyed while its view is mounted inside a host item, so the page
     * keeps QObject ownership of the item it created.
     */
    virtual void detachView() {}

    virtual void findText(const QString &text, bool forward = true,
                          bool caseSensitive = false) { Q_UNUSED(text); Q_UNUSED(forward); Q_UNUSED(caseSensitive); }
    virtual void stopFinding() {}

    /**
     * Accept an engine-native new-window request into this page. The engine
     * object stays opaque to the tab manager; only the engine that produced it
     * may interpret it. Returns false when the request cannot be adopted.
     */
    virtual bool acceptWindowRequest(QObject *request) { Q_UNUSED(request); return false; }

signals:
    void urlChanged(const QUrl &url);
    void titleChanged(const QString &title);
    void iconChanged(const QUrl &icon);
    void loadingChanged(bool loading);
    void loadProgressChanged(int progress);
    void canGoBackChanged(bool canGoBack);
    void canGoForwardChanged(bool canGoForward);
    void zoomFactorChanged(double factor);
    void loadFinished(bool ok, const QString &error);
    void renderProcessTerminated(const QString &reason, int exitCode);
    void linkHovered(const QUrl &url);
    void fullScreenChanged(bool fullScreen);
    void audibleChanged(bool audible, bool muted);

    void downloadRequested(Kestrel::EngineDownloadRequest *request);
    void permissionRequested(Kestrel::EnginePermissionRequest *request);
    void newWindowRequested(QObject *engineRequest, const QUrl &url, bool background);
    void contextMenuRequested(QObject *engineRequest);
};

} // namespace Kestrel
