import QtQuick
import QtQuick.Controls
import QtQuick.Window

/*
 * Last-resort surface for failures that happen before the shell exists.
 *
 * It deliberately avoids Theme/Controller: those services may be exactly what
 * failed to initialize. The message is shown verbatim and never replaced with a
 * fake working interface.
 */
ApplicationWindow {
    id: window

    visible: true
    width: 620
    height: 360
    minimumWidth: 480
    minimumHeight: 300
    title: "Kestrel could not start"
    color: "#F2EEE7"
    flags: Qt.Window | Qt.FramelessWindowHint

    Rectangle {
        anchors.fill: parent
        color: "#F2EEE7"

        Column {
            id: content
            width: Math.min(parent.width - 80, 520)
            anchors.centerIn: parent
            spacing: 16

            Row {
                spacing: 14
                anchors.horizontalCenter: parent.horizontalCenter

                Rectangle {
                    width: 38
                    height: 38
                    radius: 19
                    color: "#B4552D"
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        anchors.centerIn: parent
                        text: "K"
                        color: "#FFF8F3"
                        font.family: "Inter"
                        font.pixelSize: 19
                        font.weight: Font.DemiBold
                    }
                }

                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        text: "Kestrel"
                        color: "#1E242A"
                        font.family: "Inter"
                        font.pixelSize: 22
                        font.weight: Font.DemiBold
                    }

                    Text {
                        text: "Version " + startupVersion
                        color: "#8A9199"
                        font.family: "Inter"
                        font.pixelSize: 12
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: "#DCD5CA"
            }

            Text {
                width: parent.width
                text: "The browser could not start"
                color: "#1E242A"
                font.family: "Inter"
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }

            Text {
                width: parent.width
                text: startupError
                color: "#59636E"
                wrapMode: Text.WordWrap
                font.family: "Inter"
                font.pixelSize: 13
                lineHeight: 1.4
            }

            Text {
                width: parent.width
                text: "No browsing profile was modified. Fix the problem above and start Kestrel again. Diagnostics are also written to stderr."
                color: "#8A9199"
                wrapMode: Text.WordWrap
                font.family: "Inter"
                font.pixelSize: 12
                lineHeight: 1.35
            }

            Row {
                spacing: 10
                anchors.horizontalCenter: parent.horizontalCenter

                Rectangle {
                    width: quitLabel.implicitWidth + 34
                    height: 34
                    radius: 9
                    color: quitArea.containsMouse ? "#9B4523" : "#B4552D"

                    Text {
                        id: quitLabel
                        anchors.centerIn: parent
                        text: "Quit"
                        color: "#FFF8F3"
                        font.family: "Inter"
                        font.pixelSize: 13
                        font.weight: Font.Medium
                    }

                    MouseArea {
                        id: quitArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Qt.quit()
                    }
                }
            }
        }

        // Drag the frameless error window.
        MouseArea {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 44
            onPressed: window.startSystemMove()
        }
    }
}
