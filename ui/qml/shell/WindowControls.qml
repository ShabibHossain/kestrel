import QtQuick

import "../widgets"

Row {
    id: root

    spacing: 0

    IconButton {
        icon: "minimize"
        iconSize: 14
        implicitWidth: 42
        implicitHeight: 32
        subtle: true
        tooltip: "Minimize"
        onClicked: Window.window.showMinimized()
    }

    IconButton {
        icon: Window.window.visibility === Window.Maximized ? "restore" : "maximize"
        iconSize: 13
        implicitWidth: 42
        implicitHeight: 32
        subtle: true
        tooltip: Window.window.visibility === Window.Maximized ? "Restore" : "Maximize"
        onClicked: {
            if (Window.window.visibility === Window.Maximized)
                Window.window.showNormal();
            else
                Window.window.showMaximized();
        }
    }

    IconButton {
        icon: "close"
        iconSize: 14
        implicitWidth: 42
        implicitHeight: 32
        subtle: true
        dangerous: true
        tooltip: "Close"
        onClicked: Window.window.close()
    }
}
