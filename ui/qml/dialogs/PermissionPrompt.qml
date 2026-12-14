import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property var permission: Controller.pendingPermission
    property bool hasPermission: permission && permission.host !== undefined
    property bool remember: false

    width: 380
    height: layout.implicitHeight + 32
    visible: opacity > 0.01
    opacity: hasPermission ? 1.0 : 0.0
    y: hasPermission ? 12 : -20

    Behavior on opacity {
        NumberAnimation { duration: Motion.durations.fast }
    }
    Behavior on y {
        NumberAnimation {
            duration: Motion.durations.panel
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Motion.curves.emphasized
        }
    }

    onHasPermissionChanged: {
        if (hasPermission)
            remember = false;
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -5
        radius: Theme.tokens.radiusLg + 3
        color: Theme.tokens.shadowColor
        opacity: 0.55
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.tokens.radiusLg
        color: Theme.tokens.surfaceRaised
        border.width: 1
        border.color: Theme.tokens.border

        ColumnLayout {
            id: layout
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    radius: Theme.tokens.radiusMd
                    color: Theme.tokens.accentSoft

                    Icon {
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        name: "lock"
                        color: Theme.tokens.accent
                    }
                }

                Column {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        width: parent.width
                        text: root.permission.host
                            ? root.permission.host : "This site"
                        color: Theme.tokens.textPrimary
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeBase
                        font.weight: Theme.tokens.fontWeightSemibold
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width
                        text: root.permission.displayName
                            ? root.permission.displayName : "Use a browser feature"
                        color: Theme.tokens.textSecondary
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeSm
                        elide: Text.ElideRight
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: root.permission.persistent === true
                spacing: 10

                Toggle {
                    id: rememberToggle
                    checked: root.remember
                    onToggled: root.remember = checked
                }

                Text {
                    Layout.fillWidth: true
                    text: "Remember this choice for this site"
                    color: Theme.tokens.textSecondary
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeXs
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Item { Layout.fillWidth: true }

                TextButton {
                    text: "Block"
                    compact: true
                    onClicked: {
                        Controller.resolvePermission(false, root.remember);
                        root.remember = false;
                    }
                }

                TextButton {
                    text: "Allow"
                    primary: true
                    compact: true
                    onClicked: {
                        Controller.resolvePermission(true, root.remember);
                        root.remember = false;
                    }
                }
            }
        }
    }
}
