import QtQuick

Item {
    id: root

    z: 900
    enabled: Window.window
        && Window.window.visibility !== Window.Maximized
        && Window.window.visibility !== Window.FullScreen

    function begin(edges) {
        if (Window.window)
            Window.window.startSystemResize(edges);
    }

    MouseArea {
        x: 0; y: 0
        width: 6; height: parent.height
        cursorShape: Qt.SizeHorCursor
        onPressed: root.begin(Qt.LeftEdge)
    }
    MouseArea {
        x: parent.width - 6; y: 0
        width: 6; height: parent.height
        cursorShape: Qt.SizeHorCursor
        onPressed: root.begin(Qt.RightEdge)
    }
    MouseArea {
        x: 6; y: 0
        width: parent.width - 12; height: 6
        cursorShape: Qt.SizeVerCursor
        onPressed: root.begin(Qt.TopEdge)
    }
    MouseArea {
        x: 6; y: parent.height - 6
        width: parent.width - 12; height: 6
        cursorShape: Qt.SizeVerCursor
        onPressed: root.begin(Qt.BottomEdge)
    }
    MouseArea {
        x: 0; y: 0
        width: 12; height: 12
        cursorShape: Qt.SizeFDiagCursor
        onPressed: root.begin(Qt.LeftEdge | Qt.TopEdge)
    }
    MouseArea {
        x: parent.width - 12; y: 0
        width: 12; height: 12
        cursorShape: Qt.SizeBDiagCursor
        onPressed: root.begin(Qt.RightEdge | Qt.TopEdge)
    }
    MouseArea {
        x: 0; y: parent.height - 12
        width: 12; height: 12
        cursorShape: Qt.SizeBDiagCursor
        onPressed: root.begin(Qt.LeftEdge | Qt.BottomEdge)
    }
    MouseArea {
        x: parent.width - 12; y: parent.height - 12
        width: 12; height: 12
        cursorShape: Qt.SizeFDiagCursor
        onPressed: root.begin(Qt.RightEdge | Qt.BottomEdge)
    }
}
