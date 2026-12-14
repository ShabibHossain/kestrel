import QtQuick

Item {
    id: root

    property bool checked: false

    signal toggled(bool checked)

    implicitWidth: 42
    implicitHeight: 24

    // A plain Item does not take its implicit size when placed in a Row or a
    // bare Item; layouts and RowItem controls need real geometry.
    width: implicitWidth
    height: implicitHeight

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 22
        radius: height / 2
        color: root.checked ? Theme.tokens.accent : Theme.tokens.border
        opacity: root.enabled ? 1.0 : 0.5

        Behavior on color {
            ColorAnimation { duration: Motion.durations.fast }
        }
    }

    Rectangle {
        id: knob
        width: 16
        height: 16
        radius: 8
        y: (parent.height - height) / 2
        x: root.checked ? parent.width - width - 3 : 3
        color: root.checked ? Theme.tokens.onAccent : Theme.tokens.surfaceRaised

        Behavior on x {
            NumberAnimation {
                duration: Motion.durations.tab
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Motion.curves.emphasized
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            root.checked = !root.checked;
            root.toggled(root.checked);
        }
    }
}
