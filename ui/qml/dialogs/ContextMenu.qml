import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    width: 252
    height: menuColumn.height + 8
    visible: Controller.contextMenuVisible
    opacity: visible ? 1.0 : 0.0
    scale: visible ? 1.0 : 0.97
    transformOrigin: Item.TopLeft

    Behavior on opacity {
        NumberAnimation { duration: Motion.durations.menu }
    }

    property var menu: Controller.contextMenu

    Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        radius: Theme.tokens.radiusLg
        color: Theme.tokens.shadowColor
        opacity: 0.55
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.tokens.radiusMd
        color: Theme.tokens.surfaceRaised
        border.width: 1
        border.color: Theme.tokens.border
    }

    Column {
        id: menuColumn
        x: 4
        y: 4
        width: parent.width - 8
        spacing: 0

        ContextRow {
            visible: root.menu.hasLink === true
            icon: "external"
            label: "Open link in new tab"
            onTriggered: Controller.openContextLink()
        }
        ContextRow {
            visible: root.menu.hasLink === true
            icon: "copy"
            label: "Copy link address"
            onTriggered: Controller.copyContextLink()
        }
        ContextRow {
            visible: root.menu.hasSelection === true
            icon: "copy"
            label: "Copy selection"
            onTriggered: Controller.copySelection()
        }

        Rectangle {
            visible: root.menu.hasLink === true || root.menu.hasSelection === true
            width: parent.width - 12
            x: 6
            height: 1
            color: Theme.tokens.divider
        }

        ContextRow {
            icon: "back"
            label: "Back"
            available: Controller.canGoBack
            onTriggered: Controller.goBack()
        }
        ContextRow {
            icon: "forward"
            label: "Forward"
            available: Controller.canGoForward
            onTriggered: Controller.goForward()
        }
        ContextRow {
            icon: "reload"
            label: "Reload"
            onTriggered: Controller.reload()
        }
    }

    component ContextRow: Rectangle {
        id: row

        property string icon: "globe"
        property string label: ""
        property bool available: true

        signal triggered()

        width: parent ? parent.width : 0
        height: 36
        radius: Theme.tokens.radiusSm
        color: area.containsMouse && row.available ? Theme.tokens.tabHover : "transparent"
        opacity: row.available ? 1.0 : 0.45

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 10

            Icon {
                Layout.preferredWidth: 14
                Layout.preferredHeight: 14
                name: row.icon
                color: Theme.tokens.textSecondary
            }

            Text {
                Layout.fillWidth: true
                text: row.label
                color: Theme.tokens.textPrimary
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeSm
                elide: Text.ElideRight
            }
        }

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            enabled: row.available
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                Controller.hideContextMenu();
                row.triggered();
            }
        }
    }
}
