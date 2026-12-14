import QtQuick
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool open: false

    width: 396
    height: parent ? parent.height : 0
    x: open ? (parent ? parent.width - width : 0) : (parent ? parent.width : 0)

    Behavior on x {
        NumberAnimation {
            duration: Motion.durations.panel
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Motion.curves.emphasized
        }
    }

    function stateLabel(state) {
        switch (state) {
        case 0: return "Waiting";
        case 1: return "Downloading";
        case 2: return "Completed";
        case 3: return "Cancelled";
        case 4: return "Interrupted";
        }
        return "Unknown";
    }

    function sizeLabel(bytes) {
        if (!bytes || bytes <= 0)
            return "";
        var units = ["B", "KB", "MB", "GB"];
        var value = bytes;
        var unit = 0;
        while (value >= 1024 && unit < units.length - 1) {
            value /= 1024;
            unit++;
        }
        return (value >= 10 || unit === 0 ? Math.round(value) : value.toFixed(1))
            + " " + units[unit];
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.tokens.surfaceRaised

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            color: Theme.tokens.border
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Downloads"
                color: Theme.tokens.textPrimary
                font.family: Theme.tokens.fontDisplay
                font.pixelSize: Theme.tokens.fontSizeLg
                font.weight: Theme.tokens.fontWeightSemibold
                Layout.fillWidth: true
            }

            IconButton {
                icon: "close"
                iconSize: 15
                tooltip: "Close downloads"
                onClicked: Controller.closeDownloads()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: Downloads.activeCount > 0
                    ? Downloads.activeCount + " active"
                    : "No active transfers"
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeXs
                Layout.fillWidth: true
            }

            TextButton {
                text: "Folder"
                icon: "folder"
                compact: true
                onClicked: Downloads.openDirectory()
            }

            TextButton {
                text: "Clear"
                compact: true
                destructive: true
                enabled: Downloads.activeCount === 0
                onClicked: {
                    Controller.clearDownloads();
                    Controller.showToast("Finished downloads cleared");
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.tokens.divider
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: Downloads
            spacing: 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            delegate: Rectangle {
                width: list.width
                height: 78
                radius: Theme.tokens.radiusMd
                color: rowArea.containsMouse ? Theme.tokens.tabHover : "transparent"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 6
                    spacing: 5

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 30
                            radius: Theme.tokens.radiusSm
                            color: Theme.tokens.accentSoft

                            Icon {
                                anchors.centerIn: parent
                                width: 15
                                height: 15
                                name: "download"
                                color: Theme.tokens.accent
                            }
                        }

                        Column {
                            Layout.fillWidth: true
                            spacing: 1

                            Text {
                                width: parent.width
                                text: model.fileName
                                elide: Text.ElideMiddle
                                color: Theme.tokens.textPrimary
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeBase
                                font.weight: Theme.tokens.fontWeightMedium
                            }

                            Text {
                                width: parent.width
                                text: {
                                    var line = root.stateLabel(model.state);
                                    if (model.state === 1 && model.totalBytes > 0)
                                        line += "  ·  " + root.sizeLabel(model.receivedBytes)
                                            + " of " + root.sizeLabel(model.totalBytes);
                                    else if (model.state === 4 && model.interruptReason)
                                        line = "Interrupted  ·  " + model.interruptReason;
                                    return line;
                                }
                                elide: Text.ElideRight
                                color: model.state === 4 ? Theme.tokens.danger
                                     : model.state === 2 ? Theme.tokens.success
                                                          : Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                            }
                        }

                        IconButton {
                            icon: model.finished ? "trash" : "close"
                            iconSize: 13
                            implicitWidth: 26
                            implicitHeight: 26
                            subtle: true
                            dangerous: true
                            tooltip: model.finished ? "Remove from list" : "Cancel download"
                            onClicked: {
                                if (model.finished)
                                    Controller.removeDownload(index);
                                else
                                    Controller.cancelDownload(index);
                            }
                        }

                        IconButton {
                            icon: "folder"
                            iconSize: 13
                            implicitWidth: 26
                            implicitHeight: 26
                            subtle: true
                            tooltip: "Show in folder"
                            enabled: model.finished && model.state === 2
                            onClicked: Downloads.revealFile(index)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 3
                        visible: model.state === 1
                        radius: 1.5
                        color: Theme.tokens.chrome

                        Rectangle {
                            height: parent.height
                            radius: 1.5
                            width: parent.width * model.progress
                            color: Theme.tokens.accent
                        }
                    }
                }

                MouseArea {
                    id: rowArea
                    anchors.fill: parent
                    anchors.rightMargin: 62
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                }
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - 48
                visible: Downloads.count === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: "Files you download will be listed here. Kestrel always asks the engine for the destination before writing."
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeSm
                lineHeight: 1.35
            }
        }

        Text {
            Layout.fillWidth: true
            text: "Downloads folder  ·  " + Downloads.downloadDirectory()
            color: Theme.tokens.textMuted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeXs
            elide: Text.ElideMiddle
        }
    }
}
