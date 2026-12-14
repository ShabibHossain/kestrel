import QtQuick

import "../widgets"

Item {
    id: root

    property bool vertical: false
    property bool active: false
    property real tabWidth: 190
    property bool compactStyle: false
    property string tabStyle: "rounded"
    property bool showFavicons: true
    property bool showCloseButton: true
    property bool hovered: area.containsMouse

    signal closeRequested()
    signal activated()

    width: tabWidth
    height: vertical ? 38 : 32

    Rectangle {
        id: background
        anchors.fill: parent
        anchors.topMargin: root.vertical ? 2 : 3
        anchors.bottomMargin: root.vertical ? 2 : 3
        radius: root.tabStyle === "capsule" ? height / 2
              : root.tabStyle === "squared" ? Theme.tokens.radiusSm
              : Theme.tokens.radiusMd
        color: {
            if (root.active)
                return Theme.tokens.tabActive
            if (root.hovered)
                return Theme.tokens.tabHover
            if (root.tabStyle === "squared")
                return Theme.tokens.tabInactive
            return "transparent"
        }
        border.width: root.active ? 1 : 0
        border.color: Theme.tokens.border

        Behavior on color {
            ColorAnimation { duration: Motion.durations.hover }
        }
    }

    // Active marker: bottom rule for horizontal tabs, left rule for a rail.
    Rectangle {
        visible: root.active && !root.compactStyle
        width: root.vertical ? 3 : Math.max(16, root.width - 24)
        height: root.vertical ? 20 : 2
        radius: 1.5
        color: Theme.tokens.accent
        x: root.vertical ? 0 : (root.width - width) / 2
        y: root.vertical ? (root.height - height) / 2 : root.height - 4
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.right: closeButton.left
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        Item {
            width: 16
            height: 16
            anchors.verticalCenter: parent.verticalCenter

            Image {
                id: favicon
                anchors.fill: parent
                source: model.iconUrl
                sourceSize.width: 16
                sourceSize.height: 16
                fillMode: Image.PreserveAspectFit
                smooth: true
                visible: status === Image.Ready
            }

            Rectangle {
                anchors.fill: parent
                visible: favicon.status !== Image.Ready
                radius: 3
                color: root.active ? Theme.tokens.accentSoft
                                   : Theme.tokens.chromeElevated

                Text {
                    anchors.centerIn: parent
                    text: {
                        var host = "";
                        if (model.url)
                            host = String(model.url.host || "");
                        if (host.length > 0)
                            return host.charAt(0).toUpperCase();
                        return model.isNewTab ? "K" : "•";
                    }
                    color: root.active ? Theme.tokens.accent : Theme.tokens.textMuted
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: 9
                    font.weight: Theme.tokens.fontWeightSemibold
                }
            }

            Rectangle {
                visible: model.loading
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                width: 6
                height: 6
                radius: 3
                color: Theme.tokens.accent
                border.width: 1
                border.color: root.active ? Theme.tokens.tabActive
                                          : Theme.tokens.chrome

                SequentialAnimation on opacity {
                    running: model.loading && Motion.runAnimations
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.25; duration: 600; easing.type: Easing.InOutQuad }
                    NumberAnimation { to: 1.0; duration: 600; easing.type: Easing.InOutQuad }
                }
            }
        }

        Text {
            width: parent.width - 24
            anchors.verticalCenter: parent.verticalCenter
            text: model.title
            elide: Text.ElideRight
            maximumLineCount: 1
            color: root.active ? Theme.tokens.tabText : Theme.tokens.textSecondary
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeSm
            font.weight: root.active ? Theme.tokens.fontWeightMedium
                                     : Theme.tokens.fontWeightRegular
        }
    }

    IconButton {
        id: closeButton
        z: 2
        anchors.right: parent.right
        anchors.rightMargin: 5
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 22
        implicitHeight: 22
        iconSize: 12
        icon: "close"
        subtle: true
        visible: root.showCloseButton && (root.hovered || root.active)
        opacity: visible ? 1.0 : 0.0
        tooltip: "Close tab"

        Behavior on opacity {
            NumberAnimation { duration: Motion.durations.hover }
        }

        onClicked: root.closeRequested()
    }

    MouseArea {
        id: area
        z: 1
        anchors.fill: parent
        anchors.rightMargin: root.showCloseButton && (root.hovered || root.active) ? 26 : 0
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        cursorShape: Qt.PointingHandCursor
        onClicked: function(mouse) {
            if (mouse.button === Qt.MiddleButton)
                root.closeRequested();
            else
                root.activated();
        }
    }
}
