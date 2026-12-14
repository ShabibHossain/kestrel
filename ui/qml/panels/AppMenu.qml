import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool open: false

    width: 268
    height: menuColumn.height + 12
    visible: opacity > 0.01
    opacity: open ? 1.0 : 0.0
    scale: open ? 1.0 : 0.97
    transformOrigin: Item.TopRight

    Behavior on opacity {
        NumberAnimation { duration: Motion.durations.menu }
    }
    Behavior on scale {
        NumberAnimation {
            duration: Motion.durations.menu
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Motion.curves.emphasized
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -6
        radius: Theme.tokens.radiusLg + 4
        color: Theme.tokens.shadowColor
        opacity: 0.5
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.tokens.radiusLg
        color: Theme.tokens.surfaceRaised
        border.width: 1
        border.color: Theme.tokens.border
    }

    Column {
        id: menuColumn
        y: 6
        width: parent.width - 12
        x: 6
        spacing: 0

        MenuRow {
            icon: "plus"
            label: "New tab"
            shortcut: "Ctrl+T"
            onTriggered: Controller.newTab()
        }
        MenuRow {
            icon: "external"
            label: "Reopen closed tab"
            shortcut: "Ctrl+Shift+T"
            onTriggered: Controller.reopenClosedTab()
        }
        MenuRow {
            icon: "panel"
            label: "Library"
            shortcut: "Ctrl+Shift+B"
            onTriggered: Controller.toggleLibrary()
        }
        MenuRow {
            icon: "download"
            label: "Downloads"
            onTriggered: Controller.openDownloads()
        }

        Rectangle {
            width: parent.width - 16
            x: 8
            height: 1
            color: Theme.tokens.divider
        }

        Item {
            width: parent.width
            height: 42

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 8

                Text {
                    text: "Zoom"
                    color: Theme.tokens.textPrimary
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeBase
                    Layout.fillWidth: true
                }

                IconButton {
                    icon: "minimize"
                    iconSize: 13
                    implicitWidth: 24
                    implicitHeight: 24
                    tooltip: "Zoom out"
                    onClicked: Controller.zoomOut()
                }

                Text {
                    text: Controller.zoomPercent + "%"
                    color: Theme.tokens.textSecondary
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeXs
                    font.weight: Theme.tokens.fontWeightSemibold
                    horizontalAlignment: Text.AlignHCenter
                    Layout.preferredWidth: 38
                }

                IconButton {
                    icon: "plus"
                    iconSize: 13
                    implicitWidth: 24
                    implicitHeight: 24
                    tooltip: "Zoom in"
                    onClicked: Controller.zoomIn()
                }
            }
        }

        MenuRow {
            icon: Controller.fullScreen ? "restore" : "maximize"
            label: Controller.fullScreen ? "Exit full screen" : "Full screen"
            shortcut: "F11"
            onTriggered: Controller.toggleFullScreen()
        }

        Rectangle {
            width: parent.width - 16
            x: 8
            height: 1
            color: Theme.tokens.divider
        }

        MenuRow {
            icon: "settings"
            label: "Settings"
            shortcut: "Ctrl+,"
            onTriggered: Controller.openSettings()
        }
        MenuRow {
            icon: "info"
            label: "About Kestrel"
            onTriggered: Controller.openAbout()
        }

        Rectangle {
            width: parent.width - 16
            x: 8
            height: 1
            color: Theme.tokens.divider
        }

        MenuRow {
            icon: "close"
            label: "Quit"
            shortcut: "Ctrl+Q"
            dangerous: true
            onTriggered: Controller.quit()
        }
    }

    component MenuRow: Rectangle {
        id: row

        property string icon: "globe"
        property string label: ""
        property string shortcut: ""
        property bool dangerous: false

        signal triggered()

        width: parent ? parent.width : 0
        height: 38
        radius: Theme.tokens.radiusSm
        color: area.containsMouse
            ? (dangerous ? Qt.rgba(Theme.tokens.danger.r, Theme.tokens.danger.g,
                                   Theme.tokens.danger.b, 0.12)
                         : Theme.tokens.tabHover)
            : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 10
            spacing: 10

            Icon {
                Layout.preferredWidth: 15
                Layout.preferredHeight: 15
                name: row.icon
                color: row.dangerous ? Theme.tokens.danger : Theme.tokens.textSecondary
            }

            Text {
                Layout.fillWidth: true
                text: row.label
                color: row.dangerous ? Theme.tokens.danger : Theme.tokens.textPrimary
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeBase
            }

            Text {
                text: row.shortcut
                visible: row.shortcut !== ""
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontMono
                font.pixelSize: Theme.tokens.fontSizeXs
            }
        }

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                Controller.closeMenu();
                row.triggered();
            }
        }
    }
}
