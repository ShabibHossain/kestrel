import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../widgets"

Item {
    id: root

    property alias field: field
    property bool compact: false
    property bool acceptFocusRequest: true
    property string addressStyle: LayoutManager.active.addressBar
                                 && LayoutManager.active.addressBar.style
                                 ? String(LayoutManager.active.addressBar.style) : "pill"

    implicitHeight: compact ? 32 : 36
    implicitWidth: 320

    function commit() {
        if (field.text.trim() === "")
            return;
        Controller.navigateFromAddress(field.text);
        popup.close();
        Controller.focusContent();
    }

    function activateSuggestion(index) {
        if (index < 0 || index >= items.length)
            return;
        var item = items[index];
        if (item.kind === "search") {
            Controller.navigateFromAddress(query);
        } else {
            Controller.navigateTo(item.url);
        }
        popup.close();
        Controller.focusContent();
    }

    property string query: field.text

    property var historyItems: {
        var revision = History.count;
        return History.search(query, 6);
    }

    property var items: {
        var result = [];
        var text = query.trim();
        if (text.length === 0)
            return result;
        result.push({
            kind: "search",
            title: "Search " + Search.activeProviderName + " for \u201C" + text + "\u201D",
            subtitle: "",
            url: ""
        });
        for (var i = 0; i < historyItems.length; ++i) {
            var entry = historyItems[i];
            result.push({
                kind: "history",
                title: entry.title,
                subtitle: entry.domain,
                url: String(entry.url)
            });
        }
        return result;
    }

    property int selectedIndex: -1
    onQueryChanged: selectedIndex = -1

    Rectangle {
        id: fieldFrame
        anchors.fill: parent
        radius: root.addressStyle === "squared"
                ? Theme.tokens.radiusSm
                : root.addressStyle === "rounded"
                  ? Theme.tokens.radiusMd
                  : Theme.tokens.radiusPill
        color: field.activeFocus ? Theme.tokens.surfaceRaised : Theme.tokens.field
        border.width: field.activeFocus ? 1.5 : 1
        border.color: field.activeFocus ? Theme.tokens.accent : Theme.tokens.border

        Behavior on color {
            ColorAnimation { duration: Motion.durations.fast }
        }
        Behavior on border.color {
            ColorAnimation { duration: Motion.durations.fast }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 13
        anchors.rightMargin: 9
        spacing: 8

        Item {
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            Layout.alignment: Qt.AlignVCenter

            Icon {
                anchors.fill: parent
                name: {
                    var scheme = Controller.pageUrl.toString().split(":")[0];
                    if (scheme === "https")
                        return "lock";
                    if (scheme === "http")
                        return "shield-off";
                    return "globe";
                }
                color: {
                    var scheme = Controller.pageUrl.toString().split(":")[0];
                    if (scheme === "https")
                        return Theme.tokens.success;
                    if (scheme === "http")
                        return Theme.tokens.warning;
                    return Theme.tokens.textMuted;
                }
                strokeWidth: 1.7
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (Controller.securityLabel !== "")
                        Controller.showToast(Controller.securityLabel);
                }
            }
        }

        TextField {
            id: field
            Layout.fillWidth: true
            Layout.fillHeight: true
            leftPadding: 0
            rightPadding: 0
            topPadding: 0
            bottomPadding: 0
            padding: 0
            verticalAlignment: TextInput.AlignVCenter
            color: Theme.tokens.textPrimary
            placeholderText: "Search " + Search.activeProviderName + " or enter address"
            placeholderTextColor: Theme.tokens.textMuted
            selectionColor: Theme.tokens.accent
            selectedTextColor: Theme.tokens.onAccent
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeBase
            font.weight: Theme.tokens.fontWeightRegular
            background: null
            focus: true
            selectByMouse: true

            onActiveFocusChanged: {
                if (activeFocus)
                    selectAll();
            }
            onAccepted: root.commit()

            Keys.onPressed: function(event) {
                if (event.key === Qt.Key_Down) {
                    if (root.items.length > 0)
                        root.selectedIndex = Math.min(root.items.length - 1,
                                                     root.selectedIndex + 1);
                    event.accepted = true;
                } else if (event.key === Qt.Key_Up) {
                    root.selectedIndex = Math.max(-1, root.selectedIndex - 1);
                    event.accepted = true;
                } else if (event.key === Qt.Key_Escape) {
                    field.text = Controller.addressText;
                    root.selectedIndex = -1;
                    popup.close();
                    Controller.focusContent();
                    event.accepted = true;
                }
            }

            Connections {
                target: Controller
                function onAddressTextChanged() {
                    if (!field.activeFocus)
                        field.text = Controller.addressText;
                }
                function onFocusAddressRequested() {
                    if (!root.acceptFocusRequest)
                        return;
                    field.forceActiveFocus();
                    field.selectAll();
                }
            }
        }

        Rectangle {
            visible: Controller.zoomPercent !== 100
            Layout.preferredWidth: zoomLabel.implicitWidth + 12
            Layout.preferredHeight: 20
            Layout.alignment: Qt.AlignVCenter
            radius: 10
            color: Theme.tokens.accentSoft

            Text {
                id: zoomLabel
                anchors.centerIn: parent
                text: Controller.zoomPercent + "%"
                color: Theme.tokens.accent
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeXs
                font.weight: Theme.tokens.fontWeightSemibold
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: Controller.resetZoom()
            }
        }
    }

    Popup {
        id: popup
        parent: root
        y: root.height + 6
        x: 0
        width: root.width
        height: visible ? 8 + Math.min(root.items.length, 7) * 44 : 0
        visible: field.activeFocus && root.query.trim().length > 0
        padding: 0
        focus: false
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        modal: false

        background: Rectangle {
            color: Theme.tokens.surfaceRaised
            radius: Theme.tokens.radiusLg
            border.width: 1
            border.color: Theme.tokens.border
        }

        contentItem: Item {
            clip: true

            Column {
                width: parent.width
                y: 4

                Repeater {
                    model: root.items.slice(0, 7)

                    delegate: Rectangle {
                        required property var modelData
                        required property int index

                        width: popup.width
                        height: 44
                        color: index === root.selectedIndex
                            ? Theme.tokens.tabHover
                            : (rowArea.containsMouse ? Theme.tokens.tabHover : "transparent")
                        radius: Theme.tokens.radiusSm

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 14
                            spacing: 10

                            Icon {
                                Layout.preferredWidth: 15
                                Layout.preferredHeight: 15
                                name: modelData.kind === "search" ? "search" : "clock"
                                color: modelData.kind === "search"
                                    ? Theme.tokens.accent : Theme.tokens.textMuted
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
                                    font.weight: Theme.tokens.fontWeightRegular
                                }

                                Text {
                                    visible: modelData.subtitle !== ""
                                    width: parent.width
                                    text: modelData.subtitle
                                    elide: Text.ElideRight
                                    color: Theme.tokens.textMuted
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeXs
                                }
                            }

                            Text {
                                visible: modelData.url !== ""
                                text: modelData.url.replace(/^https?:\/\//, "")
                                elide: Text.ElideRight
                                Layout.maximumWidth: 210
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                            }
                        }

                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.activateSuggestion(index)
                        }
                    }
                }
            }
        }
    }
}
