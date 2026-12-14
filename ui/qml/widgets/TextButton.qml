import QtQuick

Item {
    id: root

    property string text: ""
    property string icon: ""
    property bool primary: false
    property bool destructive: false
    property bool compact: false

    signal clicked()

    implicitHeight: compact ? 28 : 34
    implicitWidth: label.implicitWidth + (root.icon !== "" ? 32 : 0)
        + (compact ? 20 : 28)

    Rectangle {
        anchors.fill: parent
        radius: Theme.tokens.radiusMd
        color: {
            if (!root.enabled)
                return Theme.tokens.tabInactive
            if (root.primary) {
                if (area.pressed)
                    return Theme.tokens.accentHover
                return Theme.tokens.accent
            }
            if (root.destructive) {
                if (area.containsMouse)
                    return Qt.rgba(Theme.tokens.danger.r, Theme.tokens.danger.g,
                                   Theme.tokens.danger.b, 0.14)
                return "transparent"
            }
            if (area.pressed)
                return Theme.tokens.tabHover
            if (area.containsMouse)
                return Theme.tokens.tabHover
            return "transparent"
        }
        border.width: root.primary ? 0 : 1
        border.color: root.destructive ? Qt.rgba(Theme.tokens.danger.r,
                                                 Theme.tokens.danger.g,
                                                 Theme.tokens.danger.b, 0.4)
                                       : Theme.tokens.border

        Behavior on color {
            ColorAnimation { duration: Motion.durations.hover }
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7

        Icon {
            visible: root.icon !== ""
            width: 15
            height: 15
            name: root.icon
            color: root.primary ? Theme.tokens.onAccent
                                : (root.destructive ? Theme.tokens.danger
                                                    : Theme.tokens.textPrimary)
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            id: label
            text: root.text
            anchors.verticalCenter: parent.verticalCenter
            color: root.primary ? Theme.tokens.onAccent
                                : (root.destructive ? Theme.tokens.danger
                                                    : Theme.tokens.textPrimary)
            font.family: Theme.tokens.fontFamily
            font.pixelSize: root.compact ? Theme.tokens.fontSizeSm
                                         : Theme.tokens.fontSizeBase
            font.weight: Theme.tokens.fontWeightMedium
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
