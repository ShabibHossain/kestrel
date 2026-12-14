import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool open: false

    anchors.fill: parent
    visible: opacity > 0.001
    opacity: open ? 1.0 : 0.0

    Behavior on opacity {
        NumberAnimation { duration: Motion.durations.fast }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.tokens.scrim

        MouseArea {
            anchors.fill: parent
            onClicked: Controller.closeAbout()
        }
    }

    Rectangle {
        width: Math.min(root.width - 120, 460)
        implicitHeight: aboutColumn.implicitHeight + 44
        anchors.centerIn: parent
        radius: Theme.tokens.radiusLg
        color: Theme.tokens.surfaceRaised
        border.width: 1
        border.color: Theme.tokens.border

        ColumnLayout {
            id: aboutColumn
            anchors.fill: parent
            anchors.margins: 24
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 14

                Logo { size: 42 }

                Column {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: "Kestrel"
                        color: Theme.tokens.textPrimary
                        font.family: Theme.tokens.fontDisplay
                        font.pixelSize: Theme.tokens.fontSizeXl
                        font.weight: Theme.tokens.fontWeightSemibold
                        font.letterSpacing: -0.6
                    }

                    Text {
                        text: "Version " + Controller.applicationVersion
                        color: Theme.tokens.textMuted
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeSm
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.topMargin: 4
                text: "A customizable desktop browser shell. Interface, themes, layouts and motion are data-driven; the rendering engine sits behind an adapter contract."
                color: Theme.tokens.textSecondary
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeSm
                wrapMode: Text.WordWrap
                lineHeight: 1.35
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: engineInfo.implicitHeight + 20
                radius: Theme.tokens.radiusMd
                color: Theme.tokens.surface
                border.width: 1
                border.color: Theme.tokens.border

                Column {
                    id: engineInfo
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 3

                    Text {
                        text: "Engine  ·  " + Controller.engineName
                        color: Theme.tokens.textPrimary
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeSm
                        font.weight: Theme.tokens.fontWeightMedium
                    }

                    Text {
                        width: parent.width
                        text: "Qt " + Engines.infoFor("chromium").version
                              + "  ·  Chromium sandbox enabled"
                        color: Theme.tokens.textMuted
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeXs
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: "Built with Qt 6 and Qt WebEngine. Inter typeface (SIL Open Font License). Gecko is researched but not embedded; see docs/GECKO-RESEARCH.md."
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeXs
                wrapMode: Text.WordWrap
                lineHeight: 1.3
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Item { Layout.fillWidth: true }
                TextButton {
                    text: "Close"
                    primary: true
                    onClicked: Controller.closeAbout()
                }
            }
        }
    }
}
