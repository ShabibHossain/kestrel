import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool vertical: LayoutManager.active.regions
        && LayoutManager.active.regions.tabStrip
        && LayoutManager.active.regions.tabStrip.position === "left"
    property real stripHeight: LayoutManager.active.regions
        && LayoutManager.active.regions.tabStrip
        ? Number(LayoutManager.active.regions.tabStrip.height || 42) : 42
    property real stripWidth: LayoutManager.active.regions
        && LayoutManager.active.regions.tabStrip
        ? Number(LayoutManager.active.regions.tabStrip.width || 244) : 244
    property var tabConfig: LayoutManager.active.tabs || ({})
    property string tabStyle: tabConfig.style || "rounded"
    property real minTabWidth: Number(tabConfig.minWidth || 120)
    property real maxTabWidth: Number(tabConfig.maxWidth || 220)
    property bool showFavicons: tabConfig.showFavicons !== false
    property bool showCloseButton: tabConfig.showCloseButton !== false

    width: vertical ? stripWidth : parent ? parent.width : 0
    height: vertical ? (parent ? parent.height : 0) : stripHeight

    Rectangle {
        anchors.fill: parent
        color: Theme.tokens.chrome
        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            visible: root.vertical
            color: Theme.tokens.divider
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            visible: !root.vertical
            color: Theme.tokens.divider
        }
    }

    // Window-drag surface. Tabs and controls sit above this.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        onPressed: {
            if (Window.window)
                Window.window.startSystemMove();
        }
        onDoubleClicked: {
            if (!Window.window)
                return;
            if (Window.window.visibility === Window.Maximized)
                Window.window.showNormal();
            else
                Window.window.showMaximized();
        }
    }

    Loader {
        anchors.fill: parent
        active: root.vertical
        sourceComponent: verticalRail
    }

    Component {
        id: verticalRail

        ColumnLayout {
            spacing: 0

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 44

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 12
                    spacing: 9
                    Logo { size: 19; Layout.alignment: Qt.AlignVCenter }
                    Text {
                        text: "Kestrel"
                        Layout.fillWidth: true
                        color: Theme.tokens.textPrimary
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeMd
                        font.weight: Theme.tokens.fontWeightSemibold
                        font.letterSpacing: 0.2
                        elide: Text.ElideRight
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                color: Theme.tokens.divider
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 30

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 16
                    anchors.verticalCenter: parent.verticalCenter
                    text: "TABS  ·  " + Tabs.count
                    color: Theme.tokens.textMuted
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeXs
                    font.weight: Theme.tokens.fontWeightSemibold
                    font.letterSpacing: 0.8
                }
            }

            ListView {
                id: verticalList
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 6
                Layout.rightMargin: 8
                model: Tabs
                spacing: 3
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.VerticalFlick

                delegate: TabItem {
                    vertical: true
                    active: model.active
                    tabWidth: verticalList.width
                    tabStyle: root.tabStyle === "capsule" ? "rounded" : root.tabStyle
                    compactStyle: root.tabStyle === "squared"
                    showFavicons: root.showFavicons
                    showCloseButton: root.showCloseButton
                    onActivated: Controller.activateTab(index)
                    onCloseRequested: Controller.closeTab(index)
                }
            }

            TextButton {
                Layout.fillWidth: true
                Layout.leftMargin: 10
                Layout.rightMargin: 10
                Layout.topMargin: 6
                Layout.bottomMargin: 8
                text: "New tab"
                icon: "plus"
                compact: true
                onClicked: Controller.newTab()
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: !root.vertical
        sourceComponent: horizontalStrip
    }

    Component {
        id: horizontalStrip

        RowLayout {
            spacing: 4

            Item {
                Layout.leftMargin: 10
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                Layout.alignment: Qt.AlignVCenter
                Logo { anchors.fill: parent; size: 20 }
            }

            ListView {
                id: horizontalList
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 4
                Layout.bottomMargin: 4
                model: Tabs
                spacing: 2
                orientation: ListView.Horizontal
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.HorizontalFlick

                property real usableWidth: Math.max(120, width - 8)
                property real delegateWidth: {
                    var count = Math.max(1, Tabs.count);
                    var gap = (count - 1) * spacing;
                    return Math.max(root.minTabWidth,
                                    Math.min(root.maxTabWidth,
                                             (usableWidth - gap) / count));
                }

                delegate: TabItem {
                    vertical: false
                    active: model.active
                    tabWidth: horizontalList.delegateWidth
                    tabStyle: root.tabStyle
                    compactStyle: root.tabStyle === "squared"
                    showFavicons: root.showFavicons
                    showCloseButton: root.showCloseButton
                    onActivated: Controller.activateTab(index)
                    onCloseRequested: Controller.closeTab(index)
                }
            }

            IconButton {
                Layout.rightMargin: 2
                icon: "plus"
                tooltip: "New tab  (Ctrl+T)"
                implicitWidth: 30
                implicitHeight: 30
                onClicked: Controller.newTab()
            }

            Item {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 0
                Layout.maximumWidth: 24
            }

            WindowControls {
                Layout.rightMargin: 4
                Layout.alignment: Qt.AlignVCenter
            }
        }
    }
}
