import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property bool open: false
    property string mode: "bookmarks"
    property bool confirmClear: false
    property real panelWidth: LayoutManager.active.regions
        && LayoutManager.active.regions.library
        ? Number(LayoutManager.active.regions.library.width || 336) : 336

    width: panelWidth
    height: parent ? parent.height : 0
    x: open ? (parent ? parent.width - width : 0) : (parent ? parent.width : 0)

    Behavior on x {
        NumberAnimation {
            duration: Motion.durations.panel
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Motion.curves.emphasized
        }
    }

    property var items: {
        var revision = Bookmarks.count + History.count + mode;
        var text = searchField.text.trim();
        if (mode === "bookmarks")
            return text.length > 0 ? Bookmarks.search(text, 200)
                                   : Bookmarks.recent(200);
        return text.length > 0 ? History.search(text, 200) : History.recent(200);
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
                text: "Library"
                color: Theme.tokens.textPrimary
                font.family: Theme.tokens.fontDisplay
                font.pixelSize: Theme.tokens.fontSizeLg
                font.weight: Theme.tokens.fontWeightSemibold
                Layout.fillWidth: true
            }

            IconButton {
                icon: "close"
                iconSize: 15
                tooltip: "Close library"
                onClicked: Controller.closeLibrary()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            radius: Theme.tokens.radiusMd
            color: Theme.tokens.chrome
            border.width: 1
            border.color: Theme.tokens.border

            Row {
                anchors.fill: parent
                anchors.margins: 3
                spacing: 3

                Repeater {
                    model: [
                        { id: "bookmarks", label: "Bookmarks", count: Bookmarks.count },
                        { id: "history", label: "History", count: History.count }
                    ]

                    delegate: Rectangle {
                        required property var modelData
                        required property int index

                        width: (parent.width - 6) / 2
                        height: parent.height
                        radius: Theme.tokens.radiusSm
                        color: root.mode === modelData.id
                            ? Theme.tokens.surfaceRaised : "transparent"
                        border.width: root.mode === modelData.id ? 1 : 0
                        border.color: Theme.tokens.border

                        Behavior on color {
                            ColorAnimation { duration: Motion.durations.fast }
                        }

                        Text {
                            anchors.centerIn: parent
                            text: modelData.label + "  " + modelData.count
                            color: root.mode === modelData.id
                                ? Theme.tokens.textPrimary : Theme.tokens.textSecondary
                            font.family: Theme.tokens.fontFamily
                            font.pixelSize: Theme.tokens.fontSizeSm
                            font.weight: root.mode === modelData.id
                                ? Theme.tokens.fontWeightSemibold
                                : Theme.tokens.fontWeightRegular
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.mode = modelData.id;
                                root.confirmClear = false;
                                searchField.text = "";
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: Theme.tokens.radiusMd
            color: Theme.tokens.field
            border.width: 1
            border.color: searchField.activeFocus
                ? Theme.tokens.accent : Theme.tokens.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 8
                spacing: 7

                Icon {
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    name: "search"
                    color: Theme.tokens.textMuted
                }

                TextField {
                    id: searchField
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    padding: 0
                    leftPadding: 0
                    rightPadding: 0
                    verticalAlignment: TextInput.AlignVCenter
                    placeholderText: "Filter " + (root.mode === "bookmarks" ? "bookmarks" : "history")
                    placeholderTextColor: Theme.tokens.textMuted
                    color: Theme.tokens.textPrimary
                    selectionColor: Theme.tokens.accent
                    selectedTextColor: Theme.tokens.onAccent
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeSm
                    background: null
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2

            Text {
                text: (root.mode === "bookmarks" ? "SAVED" : "RECENT") + "  ·  "
                      + root.items.length
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeXs
                font.weight: Theme.tokens.fontWeightSemibold
                font.letterSpacing: 0.8
                Layout.fillWidth: true
            }

            TextButton {
                visible: root.mode === "history" && History.count > 0
                text: root.confirmClear ? "Confirm clear" : "Clear"
                destructive: true
                compact: true
                onClicked: {
                    if (root.confirmClear) {
                        History.clear();
                        root.confirmClear = false;
                        Controller.showToast("History cleared");
                    } else {
                        root.confirmClear = true;
                    }
                }
            }

            TextButton {
                visible: root.confirmClear
                text: "Cancel"
                compact: true
                onClicked: root.confirmClear = false
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.items
            spacing: 2
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            delegate: Rectangle {
                required property var modelData
                required property int index

                width: list.width
                height: 54
                radius: Theme.tokens.radiusMd
                color: rowArea.containsMouse ? Theme.tokens.tabHover : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 4
                    spacing: 10

                    Rectangle {
                        Layout.preferredWidth: 28
                        Layout.preferredHeight: 28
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

                    IconButton {
                        icon: "trash"
                        iconSize: 14
                        implicitWidth: 26
                        implicitHeight: 26
                        subtle: true
                        dangerous: true
                        visible: rowArea.containsMouse
                        tooltip: root.mode === "bookmarks" ? "Remove bookmark"
                                                          : "Remove from history"
                        onClicked: {
                            if (root.mode === "bookmarks")
                                Bookmarks.remove(modelData.url);
                            else
                                History.remove(modelData.url);
                            Controller.showToast(root.mode === "bookmarks"
                                                 ? "Bookmark removed"
                                                 : "History entry removed");
                        }
                    }
                }

                MouseArea {
                    id: rowArea
                    anchors.fill: parent
                    anchors.rightMargin: 34
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Controller.navigateTo(String(modelData.url))
                }
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - 40
                visible: root.items.length === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.mode === "bookmarks"
                    ? "Save pages with the star in the toolbar. They appear here."
                    : (searchField.text.length > 0
                       ? "No history entries match that filter."
                       : "Pages you visit will appear here.")
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeSm
                lineHeight: 1.35
            }
        }

        Text {
            Layout.fillWidth: true
            text: "Stored locally in this profile"
            color: Theme.tokens.textMuted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeXs
            horizontalAlignment: Text.AlignLeft
        }
    }
}
