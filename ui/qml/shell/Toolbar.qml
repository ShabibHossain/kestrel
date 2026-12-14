import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool verticalLayout: LayoutManager.active.regions
        && LayoutManager.active.regions.tabStrip
        && LayoutManager.active.regions.tabStrip.position === "left"
    property real barHeight: LayoutManager.active.regions
        && LayoutManager.active.regions.toolbar
        ? Number(LayoutManager.active.regions.toolbar.height || 52) : 52
    property bool startPageVisible: false

    height: barHeight
    width: parent ? parent.width : 0

    Rectangle {
        anchors.fill: parent
        color: Theme.tokens.chrome

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.tokens.divider
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: root.verticalLayout ? 8 : 10
        anchors.rightMargin: 8
        anchors.topMargin: 6
        anchors.bottomMargin: 7
        spacing: 4

        IconButton {
            icon: "back"
            tooltip: "Back  (Alt+Left)"
            enabled: Controller.canGoBack
            onClicked: Controller.goBack()
        }

        IconButton {
            icon: "forward"
            tooltip: "Forward  (Alt+Right)"
            enabled: Controller.canGoForward
            onClicked: Controller.goForward()
        }

        IconButton {
            icon: Controller.loading ? "stop" : "reload"
            tooltip: Controller.loading ? "Stop loading" : "Reload  (Ctrl+R)"
            onClicked: Controller.reloadOrStop()
        }

        Item { Layout.preferredWidth: 6 }

        AddressBar {
            id: addressBar
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(36, root.barHeight - 12)
            compact: root.barHeight < 46
            acceptFocusRequest: !root.startPageVisible
        }

        Item { Layout.preferredWidth: 4 }

        IconButton {
            icon: Controller.bookmarked ? "star-filled" : "star"
            tooltip: Controller.bookmarked ? "Remove bookmark" : "Bookmark this page  (Ctrl+D)"
            enabled: Controller.activeTab !== null && !Controller.activeTab.isNewTab
            onClicked: Controller.toggleBookmark()
        }

        Item {
            implicitWidth: 34
            implicitHeight: 34

            IconButton {
                anchors.fill: parent
                icon: "download"
                tooltip: "Downloads"
                active: Controller.downloadsOpen
                onClicked: Controller.openDownloads()
            }

            Rectangle {
                visible: Downloads.count > 0
                width: badgeLabel.implicitWidth + 8
                height: 15
                radius: 8
                color: Theme.tokens.accent
                anchors.right: parent.right
                anchors.rightMargin: -1
                anchors.top: parent.top
                anchors.topMargin: 1

                Text {
                    id: badgeLabel
                    anchors.centerIn: parent
                    text: Downloads.count > 9 ? "9+" : String(Downloads.count)
                    color: Theme.tokens.onAccent
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: 9
                    font.weight: Theme.tokens.fontWeightSemibold
                }
            }
        }

        IconButton {
            icon: "panel"
            tooltip: "Library  (Ctrl+Shift+B)"
            active: Controller.libraryOpen
            onClicked: Controller.toggleLibrary()
        }

        IconButton {
            icon: "menu"
            tooltip: "Menu"
            active: Controller.menuOpen
            onClicked: Controller.openMenu()
        }

        WindowControls {
            visible: root.verticalLayout
            Layout.leftMargin: 4
            Layout.alignment: Qt.AlignVCenter
        }
    }

    Rectangle {
        id: progress
        visible: Controller.loading
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        height: 2
        width: parent.width * Math.max(0, Math.min(1, Controller.loadProgress / 100.0))
        color: Theme.tokens.accent
        radius: 1

        Behavior on width {
            NumberAnimation { duration: Motion.durations.fast }
        }
    }
}
