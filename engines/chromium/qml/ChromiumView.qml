import QtQuick
import QtWebEngine

/*
 * The single auditable boundary between Kestrel and Qt WebEngine.
 *
 * Public WebEngineView API only: no private headers, no unsafe flags, no
 * access to Chromium process internals. ChromiumPage owns this item and
 * receives normalized state through controller report slots.
 */
Item {
    id: root
    clip: true

    property var controller: null
    property var engineProfile: null
    property alias webView: view

    // Engine operations invoked by ChromiumPage. Kept as JS functions so the
    // C++ side can use QMetaObject::invokeMethod without depending on private
    // QQuickWebEngineView types.
    function navigateTo(target) {
        view.url = target;
    }

    function goBack() {
        if (view.canGoBack)
            view.goBack();
    }

    function goForward() {
        if (view.canGoForward)
            view.goForward();
    }

    function reloadPage() {
        view.reload();
    }

    function stopLoading() {
        view.stop();
    }

    function setZoom(z) {
        view.zoomFactor = z;
    }

    function takeFocus() {
        view.forceActiveFocus();
    }

    function executeScript(script, requestId) {
        view.runJavaScript(script, function(result) {
            if (root.controller)
                root.controller.reportScriptResult(requestId, result, "");
        });
    }

    function adoptWindowRequest(request) {
        try {
            request.openIn(view);
            return true;
        } catch (e) {
            console.warn("Kestrel: failed to adopt window request: " + e);
            return false;
        }
    }

    WebEngineView {
        id: view
        anchors.fill: parent
        profile: root.engineProfile
        focus: true

        onUrlChanged: {
            if (root.controller)
                root.controller.reportUrlChanged(view.url);
        }
        onTitleChanged: {
            if (root.controller)
                root.controller.reportTitleChanged(view.title);
        }
        onIconChanged: {
            if (root.controller)
                root.controller.reportIconChanged(view.icon);
        }
        onLoadingChanged: function(loadRequest) {
            if (!root.controller)
                return;
            if (loadRequest.status === WebEngineView.LoadStartedStatus) {
                root.controller.reportLoadStarted();
            } else if (loadRequest.status === WebEngineView.LoadSucceededStatus) {
                root.controller.reportLoadFinished(true, "");
            } else if (loadRequest.status === WebEngineView.LoadFailedStatus) {
                root.controller.reportLoadFinished(false, loadRequest.errorString);
            } else {
                root.controller.reportLoadStopped();
            }
        }
        onLoadProgressChanged: {
            if (root.controller)
                root.controller.reportProgress(view.loadProgress);
        }
        onZoomFactorChanged: {
            if (root.controller)
                root.controller.reportZoomFactor(view.zoomFactor);
        }
        onCanGoBackChanged: {
            if (root.controller)
                root.controller.reportNavigationState(view.canGoBack, view.canGoForward);
        }
        onCanGoForwardChanged: {
            if (root.controller)
                root.controller.reportNavigationState(view.canGoBack, view.canGoForward);
        }
        onPermissionRequested: function(permission) {
            if (root.controller)
                root.controller.reportPermission(permission);
            else
                permission.deny();
        }
        onNewWindowRequested: function(request) {
            if (!root.controller) {
                return;
            }
            root.controller.reportNewWindow(
                request,
                request.requestedUrl,
                request.destination === WebEngineNewWindowRequest.InNewBackgroundTab);
        }
        onContextMenuRequested: function(request) {
            if (root.controller)
                root.controller.reportContextMenu(request);
        }
        onFullScreenRequested: function(request) {
            // Kestrel owns the shell; the engine may only enter full screen
            // when the shell explicitly grants it. The shell responds to the
            // normalized signal by switching the window state.
            request.accept();
            if (root.controller)
                root.controller.reportFullScreen(true);
        }
        onIsFullScreenChanged: {
            if (root.controller)
                root.controller.reportFullScreen(view.isFullScreen);
        }
        onRenderProcessTerminated: function(status, code) {
            if (root.controller)
                root.controller.reportRenderTerminated(status, code);
        }
        onLinkHovered: function(hoveredUrl) {
            if (root.controller)
                root.controller.reportLinkHovered(hoveredUrl);
        }
        onRecentlyAudibleChanged: {
            if (root.controller)
                root.controller.reportAudioState(view.recentlyAudible, view.audioMuted);
        }
        onAudioMutedChanged: {
            if (root.controller)
                root.controller.reportAudioState(view.recentlyAudible, view.audioMuted);
        }
    }

    // Downloads are announced by the shared profile, not by each view. Match
    // the request to this view so multi-tab sessions attribute files correctly.
    Connections {
        target: root.engineProfile

        function onDownloadRequested(download) {
            if (!download || download.view !== view)
                return;
            if (root.controller)
                root.controller.reportDownload(download);
            else
                download.cancel();
        }
    }
}
