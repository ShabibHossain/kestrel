import QtQuick
import QtQuick.Layouts

import "../widgets"
import "../shell"

Item {
    id: root

    property var recents: {
        var revision = History.count;
        return History.recent(5);
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.tokens.bg
    }

    // Soft accent wash for depth without decoration-heavy chrome.
    Rectangle {
        width: parent.width
        height: 300
        anchors.top: parent.top
        opacity: 0.4
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.tokens.accentSoft }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        clip: true
        contentHeight: Math.max(height, content.y + content.height + 48)
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: content
            width: Math.min(flick.width - 96, 680)
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(40, (flick.height - height) / 2)

        Row {
            spacing: 14
            anchors.horizontalCenter: parent.horizontalCenter

            Logo {
                size: 40
                anchors.verticalCenter: parent.verticalCenter
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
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
                    text: "A quiet place to browse"
                    color: Theme.tokens.textMuted
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeSm
                }
            }
        }

        Item { width: 1; height: 34 }

        Text {
            text: "Where to?"
            color: Theme.tokens.textPrimary
            font.family: Theme.tokens.fontDisplay
            font.pixelSize: Theme.tokens.fontSizeLg
            font.weight: Theme.tokens.fontWeightSemibold
            font.letterSpacing: -0.2
            anchors.horizontalCenter: parent.horizontalCenter
        }

        Item { width: 1; height: 14 }

        AddressBar {
            width: parent.width
            height: 48
            acceptFocusRequest: true
        }

        Item { width: 1; height: 26 }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.tokens.divider
        }

        Item { width: 1; height: 18 }

        Text {
            text: "RECENT"
            color: Theme.tokens.textMuted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeXs
            font.weight: Theme.tokens.fontWeightSemibold
            font.letterSpacing: 0.9
        }

        Item { width: 1; height: 10 }

        Rectangle {
            width: parent.width
            height: recents.length > 0 ? recentColumn.height + 12 : emptyHint.height + 28
            radius: Theme.tokens.radiusLg
            color: Theme.tokens.surface
            border.width: 1
            border.color: Theme.tokens.border

            Column {
                id: recentColumn
                width: parent.width - 12
                x: 6
                y: 6
                spacing: 0
                visible: root.recents.length > 0

                Repeater {
                    model: root.recents

                    delegate: Rectangle {
                        required property var modelData
                        required property int index

                        width: recentColumn.width
                        height: 48
                        radius: Theme.tokens.radiusMd
                        color: rowArea.containsMouse ? Theme.tokens.tabHover : "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 12
                            spacing: 12

                            Rectangle {
                                Layout.preferredWidth: 26
                                Layout.preferredHeight: 26
                                radius: Theme.tokens.radiusSm
                                color: Theme.tokens.accentSoft

                                Text {
                                    anchors.centerIn: parent
                                    text: String(modelData.initial || "?")
                                    color: Theme.tokens.accent
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeSm
                                    font.weight: Theme.tokens.fontWeightSemibold
                                }
                            }

                            Column {
                                Layout.fillWidth: true
                                spacing: 1

                                Text {
                                    width: parent.width
                                    text: modelData.title
                                    elide: Text.ElideRight
                                    color: Theme.tokens.textPrimary
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeBase
                                    font.weight: Theme.tokens.fontWeightMedium
                                }

                                Text {
                                    width: parent.width
                                    text: modelData.domain
                                    elide: Text.ElideRight
                                    color: Theme.tokens.textMuted
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeXs
                                }
                            }

                            Icon {
                                Layout.preferredWidth: 14
                                Layout.preferredHeight: 14
                                name: "chevron-right"
                                color: Theme.tokens.textMuted
                            }
                        }

                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: Controller.navigateTo(String(modelData.url))
                        }
                    }
                }
            }

            Text {
                id: emptyHint
                visible: root.recents.length === 0
                width: parent.width - 32
                anchors.centerIn: parent
                text: "Pages you visit will show up here."
                horizontalAlignment: Text.AlignHCenter
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeSm
            }
        }

        Item { width: 1; height: 22 }

        Row {
            spacing: 18
            anchors.horizontalCenter: parent.horizontalCenter

            Repeater {
                model: [
                    { keys: "Ctrl+T", label: "new tab" },
                    { keys: "Ctrl+L", label: "address bar" },
                    { keys: "Ctrl+Shift+B", label: "library" }
                ]

                delegate: Row {
                    spacing: 6
                    Text {
                        text: modelData.keys
                        color: Theme.tokens.textSecondary
                        font.family: Theme.tokens.fontMono
                        font.pixelSize: Theme.tokens.fontSizeXs
                    }
                    Text {
                        text: modelData.label
                        color: Theme.tokens.textMuted
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeXs
                    }
                }
            }
        }
    }
    }
}
