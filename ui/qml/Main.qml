import QtQuick
import QtQuick.Controls
import QtQuick.Window

import "shell"
import "panels"
import "dialogs"
import "pages"
import "widgets"

/*
 * Kestrel's application window.
 *
 * The shell composes region components (tab strip, toolbar, page host,
 * overlays) from layout data. No visual constants live here: colors, radii,
 * type, spacing and motion all come from the active theme and motion policy.
 */
ApplicationWindow {
    id: window

    visible: true
    width: 1280
    height: 860
    minimumWidth: 560
    minimumHeight: 380
    title: Controller.pageTitle !== ""
           ? Controller.pageTitle + " — Kestrel"
           : "Kestrel"
    color: Theme.tokens.bg
    flags: Qt.FramelessWindowHint

    readonly property var regions: LayoutManager.active.regions || ({})
    readonly property bool verticalTabs: !!(regions.tabStrip
                                            && regions.tabStrip.position === "left")
    readonly property bool chromeVisible: !Controller.fullScreen
    readonly property real tabStripHeight: chromeVisible && !verticalTabs
        ? Number(regions.tabStrip && regions.tabStrip.height || 42) : 0
    readonly property real tabStripWidth: chromeVisible && verticalTabs
        ? Number(regions.tabStrip && regions.tabStrip.width || 244) : 0
    readonly property real toolbarHeight: chromeVisible
        ? Number(regions.toolbar && regions.toolbar.height || 52) : 0
    readonly property real contentX: verticalTabs ? tabStripWidth : 0
    readonly property real contentY: verticalTabs
        ? toolbarHeight : tabStripHeight + toolbarHeight

    readonly property var activeTab: Controller.activeTab
    readonly property bool startPageVisible: activeTab ? activeTab.isNewTab : true

    property bool wasMaximized: false

    Component.onCompleted: {
        if (window.startPageVisible)
            Qt.callLater(Controller.focusAddress);
    }

    // ------------------------------------------------------------- chrome

    TabStrip {
        id: tabStrip

        visible: window.chromeVisible
        x: 0
        y: 0
        width: window.verticalTabs ? window.tabStripWidth : window.width
        height: window.verticalTabs ? window.height : window.tabStripHeight
    }

    Toolbar {
        id: toolbar

        visible: window.chromeVisible
        x: window.verticalTabs ? window.tabStripWidth : 0
        y: window.verticalTabs ? 0 : window.tabStripHeight
        width: window.width - x
        height: window.toolbarHeight
        verticalLayout: window.verticalTabs
        startPageVisible: window.startPageVisible
    }

    // --------------------------------------------------------- page region

    Item {
        id: browserArea

        x: window.contentX
        y: window.contentY
        width: window.width - x
        height: window.height - y
        clip: true

        Rectangle {
            anchors.fill: parent
            color: Theme.tokens.bg
        }

        EngineViewHost {
            id: engineHost
            anchors.fill: parent
            tab: window.activeTab
            visible: !window.startPageVisible
        }

        Loader {
            id: startPage
            anchors.fill: parent
            visible: active
            active: window.startPageVisible
            source: "pages/StartPage.qml"
        }

        // Engine process crash: state is explicit, never a blank white page.
        Rectangle {
            visible: window.activeTab !== null && window.activeTab.crashed
            anchors.fill: parent
            color: Theme.tokens.bg

            Column {
                width: Math.min(parent.width - 80, 460)
                anchors.centerIn: parent
                spacing: 14

                Text {
                    width: parent.width
                    text: "This page stopped responding"
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.tokens.textPrimary
                    font.family: Theme.tokens.fontDisplay
                    font.pixelSize: Theme.tokens.fontSizeLg
                    font.weight: Theme.tokens.fontWeightSemibold
                }

                Text {
                    width: parent.width
                    text: window.activeTab ? window.activeTab.crashReason : ""
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: Theme.tokens.textMuted
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeSm
                    lineHeight: 1.35
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 10

                    TextButton {
                        text: "Reload page"
                        icon: "reload"
                        primary: true
                        onClicked: Controller.retry()
                    }
                }
            }
        }

        // ----------------------------------------------------------- panels

        LibraryPanel {
            id: libraryPanel
            z: 60
            open: Controller.libraryOpen
        }

        DownloadsPanel {
            id: downloadsPanel
            z: 60
            open: Controller.downloadsOpen
        }

        // Dismisses the page context menu without blocking the panel above it.
        MouseArea {
            anchors.fill: parent
            z: 70
            visible: Controller.contextMenuVisible
            acceptedButtons: Qt.AllButtons
            onPressed: Controller.hideContextMenu()
        }

        ContextMenu {
            id: contextMenu

            z: 80
            x: Controller.contextMenuVisible
               ? Math.max(6, Math.min(browserArea.width - width - 6,
                                     Number(Controller.contextMenu.x || 0)))
               : 0
            y: Controller.contextMenuVisible
               ? Math.max(6, Math.min(browserArea.height - height - 6,
                                     Number(Controller.contextMenu.y || 0)))
               : 0
        }

        PermissionPrompt {
            z: 90
            x: (browserArea.width - width) / 2
        }

        // Link-preview status line.
        Rectangle {
            visible: Controller.statusText !== ""
            z: 95
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.leftMargin: 10
            anchors.bottomMargin: 10
            width: Math.min(statusLabel.implicitWidth + 20, browserArea.width - 20)
            height: 24
            radius: Theme.tokens.radiusPill
            color: Theme.tokens.overlay

            Text {
                id: statusLabel
                anchors.centerIn: parent
                width: parent.width - 16
                text: Controller.statusText
                elide: Text.ElideMiddle
                color: Theme.tokens.textInverted
                font.family: Theme.tokens.fontMono
                font.pixelSize: Theme.tokens.fontSizeXs
            }
        }
    }

    // -------------------------------------------------------------- menus

    AppMenu {
        id: appMenu
        z: 200
        open: Controller.menuOpen
        x: window.width - width - 10
        y: window.contentY + 6
    }

    // -------------------------------------------------------------- toast

    Rectangle {
        id: toast

        z: 300
        visible: opacity > 0.01
        opacity: Controller.toast !== "" ? 1.0 : 0.0
        anchors.horizontalCenter: parent.horizontalCenter
        y: window.height - height - 28
        width: toastLabel.implicitWidth + 30
        height: 36
        radius: Theme.tokens.radiusPill
        color: Theme.tokens.overlay

        Behavior on opacity {
            NumberAnimation { duration: Motion.durations.fast }
        }

        Text {
            id: toastLabel
            anchors.centerIn: parent
            text: Controller.toast
            color: Theme.tokens.textInverted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeSm
            font.weight: Theme.tokens.fontWeightMedium
        }
    }

    // --------------------------------------------------------- modal layers

    SettingsDialog {
        id: settingsDialog
        z: 400
        open: Controller.settingsOpen
    }

    AboutDialog {
        id: aboutDialog
        z: 410
        open: Controller.aboutOpen
    }

    WindowResizer {
        z: 500
    }

    // ------------------------------------------------------------ behaviour

    Connections {
        target: Controller

        function onFullScreenChanged() {
            if (Controller.fullScreen) {
                window.wasMaximized = window.visibility === Window.Maximized;
                window.showFullScreen();
            } else if (window.wasMaximized) {
                window.showMaximized();
            } else {
                window.showNormal();
            }
        }
    }

    Connections {
        target: Search

        function onErrorOccurred(message) {
            Controller.showToast(message);
        }
    }

    Shortcut {
        sequence: "Ctrl+T"
        onActivated: Controller.newTab()
    }
    Shortcut {
        sequence: "Ctrl+Shift+T"
        onActivated: Controller.reopenClosedTab()
    }
    Shortcut {
        sequence: "Ctrl+W"
        onActivated: Controller.closeActiveTab()
    }
    Shortcut {
        sequence: "Ctrl+L"
        onActivated: Controller.focusAddress()
    }
    Shortcut {
        sequence: "Ctrl+R"
        onActivated: Controller.reload()
    }
    Shortcut {
        sequence: "F5"
        onActivated: Controller.reload()
    }
    Shortcut {
        sequence: "Ctrl+D"
        onActivated: Controller.toggleBookmark()
    }
    Shortcut {
        sequence: "Ctrl+Shift+B"
        onActivated: Controller.toggleLibrary()
    }
    Shortcut {
        sequence: "Ctrl+,"
        onActivated: Controller.openSettings()
    }
    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: Controller.quit()
    }
    Shortcut {
        sequence: "Alt+Left"
        onActivated: Controller.goBack()
    }
    Shortcut {
        sequence: "Alt+Right"
        onActivated: Controller.goForward()
    }
    Shortcut {
        sequence: "Ctrl+Tab"
        onActivated: Controller.nextTab()
    }
    Shortcut {
        sequence: "Ctrl+Shift+Tab"
        onActivated: Controller.previousTab()
    }
    Shortcut {
        sequence: "Ctrl+="
        onActivated: Controller.zoomIn()
    }
    Shortcut {
        sequence: "Ctrl++"
        onActivated: Controller.zoomIn()
    }
    Shortcut {
        sequence: "Ctrl+-"
        onActivated: Controller.zoomOut()
    }
    Shortcut {
        sequence: "Ctrl+0"
        onActivated: Controller.resetZoom()
    }
    Shortcut {
        sequence: "F11"
        onActivated: Controller.toggleFullScreen()
    }
}
