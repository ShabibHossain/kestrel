import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string icon: "globe"
    property string tooltip: ""
    property bool active: false
    property bool subtle: false
    property bool dangerous: false
    property real iconSize: 18
    property color tint: {
        if (!enabled)
            return Theme.tokens.textMuted
        if (dangerous && area.containsMouse)
            return Theme.tokens.danger
        if (active)
            return Theme.tokens.accent
        return subtle ? Theme.tokens.textSecondary : Theme.tokens.textPrimary
    }

    signal clicked()

    implicitWidth: 34
    implicitHeight: 34
    opacity: enabled ? 1.0 : 0.45

    Rectangle {
        id: background
        anchors.fill: parent
        radius: Theme.tokens.radiusMd
        color: {
            if (!root.enabled)
                return "transparent"
            if (area.pressed)
                return Qt.rgba(Theme.tokens.accent.r, Theme.tokens.accent.g,
                               Theme.tokens.accent.b, 0.18)
            if (area.containsMouse)
                return root.dangerous ? Qt.rgba(Theme.tokens.danger.r,
                                                Theme.tokens.danger.g,
                                                Theme.tokens.danger.b, 0.13)
                                      : Theme.tokens.tabHover
            if (root.active)
                return Qt.rgba(Theme.tokens.accent.r, Theme.tokens.accent.g,
                               Theme.tokens.accent.b, 0.13)
            return "transparent"
        }

        Behavior on color {
            ColorAnimation { duration: Motion.durations.hover }
        }
    }

    Icon {
        anchors.centerIn: parent
        width: root.iconSize
        height: root.iconSize
        name: root.icon
        color: root.tint
        strokeWidth: root.iconSize < 16 ? 2.0 : 1.8

        Behavior on color {
            ColorAnimation { duration: Motion.durations.hover }
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: root.enabled
        onClicked: root.clicked()
    }

    ToolTip {
        visible: area.containsMouse && root.tooltip !== ""
        text: root.tooltip
        delay: 550
        padding: 0
        background: Rectangle {
            color: Theme.tokens.textPrimary
            radius: Theme.tokens.radiusSm
        }
        contentItem: Text {
            text: root.tooltip
            color: Theme.tokens.textInverted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeXs
            font.weight: Theme.tokens.fontWeightMedium
            leftPadding: 8
            rightPadding: 8
            topPadding: 4
            bottomPadding: 4
        }
    }
}
