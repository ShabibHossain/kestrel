import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

import "../widgets"

Item {
    id: root

    property bool open: false
    property int page: 0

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
            onClicked: Controller.closeSettings()
        }
    }

    Rectangle {
        id: panel
        width: Math.min(parent.width - 96, 860)
        height: Math.min(parent.height - 80, 640)
        anchors.centerIn: parent
        radius: Theme.tokens.radiusLg
        color: Theme.tokens.surfaceRaised
        border.width: 1
        border.color: Theme.tokens.border
        clip: true
        scale: root.open ? 1.0 : 0.98

        Behavior on scale {
            NumberAnimation {
                duration: Motion.durations.panel
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Motion.curves.emphasized
            }
        }

        MouseArea { anchors.fill: parent }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 200
                Layout.fillHeight: true
                color: Theme.tokens.chrome

                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 1
                    color: Theme.tokens.border
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 6
                        Layout.topMargin: 4
                        Layout.bottomMargin: 10
                        spacing: 8

                        Logo { size: 18 }
                        Text {
                            text: "Settings"
                            Layout.fillWidth: true
                            color: Theme.tokens.textPrimary
                            font.family: Theme.tokens.fontDisplay
                            font.pixelSize: Theme.tokens.fontSizeMd
                            font.weight: Theme.tokens.fontWeightSemibold
                        }
                    }

                    Repeater {
                        model: [
                            { label: "Appearance", icon: "star" },
                            { label: "Browsing", icon: "globe" },
                            { label: "Privacy", icon: "lock" },
                            { label: "Profiles", icon: "panel" },
                            { label: "Engines", icon: "settings" }
                        ]

                        delegate: Rectangle {
                            required property var modelData
                            required property int index

                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            radius: Theme.tokens.radiusMd
                            color: root.page === index ? Theme.tokens.surfaceRaised
                                                       : "transparent"
                            border.width: root.page === index ? 1 : 0
                            border.color: Theme.tokens.border

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 8
                                spacing: 9

                                Icon {
                                    Layout.preferredWidth: 15
                                    Layout.preferredHeight: 15
                                    name: modelData.icon
                                    color: root.page === index
                                        ? Theme.tokens.accent : Theme.tokens.textSecondary
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.label
                                    color: root.page === index
                                        ? Theme.tokens.textPrimary : Theme.tokens.textSecondary
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeBase
                                    font.weight: root.page === index
                                        ? Theme.tokens.fontWeightMedium
                                        : Theme.tokens.fontWeightRegular
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.page = index
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Text {
                        Layout.leftMargin: 6
                        text: "Kestrel " + Controller.applicationVersion
                        color: Theme.tokens.textMuted
                        font.family: Theme.tokens.fontFamily
                        font.pixelSize: Theme.tokens.fontSizeXs
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                StackLayout {
                    anchors.fill: parent
                    currentIndex: root.page

                    // ------------------------------------------------- Appearance
                    Flickable {
                        clip: true
                        contentHeight: appearanceColumn.height + 44
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: appearanceColumn
                            x: 24
                            y: 20
                            width: panel.width - 200 - 48
                            spacing: 14

                            PaneHeading {
                                title: "Appearance"
                                subtitle: "Themes and layouts are data. Kestrel ships with four themes and four layouts; drop your own JSON into the profile folder to extend them."
                            }

                            Text {
                                text: "THEME"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 10

                                Repeater {
                                    model: Theme.availableThemes

                                    delegate: Rectangle {
                                        required property var modelData

                                        width: 188
                                        height: 70
                                        radius: Theme.tokens.radiusMd
                                        color: Theme.tokens.surface
                                        border.width: Theme.activeThemeId === modelData.id ? 1.5 : 1
                                        border.color: Theme.activeThemeId === modelData.id
                                            ? Theme.tokens.accent : Theme.tokens.border

                                        Row {
                                            anchors.fill: parent
                                            anchors.margins: 8
                                            spacing: 10

                                            Rectangle {
                                                width: 44
                                                height: parent.height
                                                radius: Theme.tokens.radiusSm
                                                color: modelData.bg
                                                border.width: 1
                                                border.color: Theme.tokens.border

                                                Rectangle {
                                                    width: parent.width * 0.62
                                                    height: 8
                                                    radius: 4
                                                    x: 5
                                                    y: 8
                                                    color: modelData.textPrimary
                                                    opacity: 0.85
                                                }
                                                Rectangle {
                                                    width: 14
                                                    height: 14
                                                    radius: 7
                                                    x: 5
                                                    y: parent.height - 21
                                                    color: modelData.accent
                                                }
                                                Rectangle {
                                                    width: 16
                                                    height: 5
                                                    radius: 2.5
                                                    x: 24
                                                    y: parent.height - 16.5
                                                    color: modelData.surface
                                                    border.width: 1
                                                    border.color: Theme.tokens.border
                                                }
                                            }

                                            Column {
                                                width: parent.width - 54
                                                anchors.verticalCenter: parent.verticalCenter
                                                spacing: 2

                                                Text {
                                                    width: parent.width
                                                    text: modelData.name
                                                    color: Theme.tokens.textPrimary
                                                    elide: Text.ElideRight
                                                    font.family: Theme.tokens.fontFamily
                                                    font.pixelSize: Theme.tokens.fontSizeBase
                                                    font.weight: Theme.tokens.fontWeightMedium
                                                }

                                                Text {
                                                    width: parent.width
                                                    text: (modelData.variant === "dark" ? "Dark" : "Light")
                                                          + " · " + (modelData.author || "Kestrel")
                                                    color: Theme.tokens.textMuted
                                                    elide: Text.ElideRight
                                                    font.family: Theme.tokens.fontFamily
                                                    font.pixelSize: Theme.tokens.fontSizeXs
                                                }
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: Theme.setTheme(modelData.id)
                                        }
                                    }
                                }
                            }

                            Text {
                                text: "ACCENT"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                                Layout.topMargin: 4
                            }

                            Row {
                                spacing: 9

                                Repeater {
                                    model: ["#B4552D", "#3E7A5B", "#4A6FA5",
                                            "#8A5A9E", "#A97423", "#2F7C86"]

                                    delegate: Rectangle {
                                        required property string modelData

                                        width: 26
                                        height: 26
                                        radius: 13
                                        color: modelData
                                        border.width: Settings.setting("accentColor") === modelData ? 2 : 1
                                        border.color: Settings.setting("accentColor") === modelData
                                            ? Theme.tokens.textPrimary : Theme.tokens.border

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: Theme.setAccentColor(modelData)
                                        }
                                    }
                                }

                                TextButton {
                                    text: "Default"
                                    compact: true
                                    onClicked: Theme.setAccentColor("")
                                }
                            }

                            Text {
                                text: "LAYOUT"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                                Layout.topMargin: 6
                            }

                            Row {
                                spacing: 10

                                Repeater {
                                    model: LayoutManager.availableLayouts

                                    delegate: Rectangle {
                                        required property var modelData

                                        width: 164
                                        height: 58
                                        radius: Theme.tokens.radiusMd
                                        color: LayoutManager.activeLayoutId === modelData.id
                                            ? Theme.tokens.accentSoft : Theme.tokens.surface
                                        border.width: LayoutManager.activeLayoutId === modelData.id ? 1.5 : 1
                                        border.color: LayoutManager.activeLayoutId === modelData.id
                                            ? Theme.tokens.accent : Theme.tokens.border

                                        Column {
                                            anchors.fill: parent
                                            anchors.margins: 9
                                            spacing: 2

                                            Text {
                                                text: modelData.name
                                                color: Theme.tokens.textPrimary
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeBase
                                                font.weight: Theme.tokens.fontWeightMedium
                                            }

                                            Text {
                                                text: "Tabs " + (modelData.tabPosition === "left"
                                                                 ? "on the left" : "on top")
                                                color: Theme.tokens.textMuted
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeXs
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: LayoutManager.setLayout(modelData.id)
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.topMargin: 8
                                height: 1
                                color: Theme.tokens.divider
                            }

                            Text {
                                text: "MOTION"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                            }

                            RowItem {
                                title: "Interface animations"
                                subtitle: "Transitions for tabs, panels and hover states."
                                Toggle {
                                    checked: Motion.enabled
                                    onToggled: Motion.setEnabled(checked)
                                }
                            }

                            RowItem {
                                title: "Reduce motion"
                                subtitle: "Resolve every duration to zero, including theme transitions."
                                Toggle {
                                    checked: Motion.reduceMotion
                                    onToggled: Motion.setReduceMotion(checked)
                                }
                            }

                            RowItem {
                                title: "Speed"
                                subtitle: "Multiplier applied to all durations."
                                Row {
                                    spacing: 4
                                    Repeater {
                                        model: [0.75, 1.0, 1.25, 1.5]
                                        delegate: Rectangle {
                                            required property real modelData
                                            width: 48
                                            height: 26
                                            radius: Theme.tokens.radiusSm
                                            color: Math.abs(Motion.speed - modelData) < 0.01
                                                ? Theme.tokens.accentSoft : "transparent"
                                            border.width: 1
                                            border.color: Math.abs(Motion.speed - modelData) < 0.01
                                                ? Theme.tokens.accent : Theme.tokens.border

                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData + "×"
                                                color: Math.abs(Motion.speed - modelData) < 0.01
                                                    ? Theme.tokens.accent : Theme.tokens.textSecondary
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeXs
                                            }

                                            MouseArea {
                                                anchors.fill: parent
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: Motion.setSpeed(modelData)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // ------------------------------------------------- Browsing
                    Flickable {
                        clip: true
                        contentHeight: browsingColumn.height + 44
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: browsingColumn
                            x: 24
                            y: 20
                            width: panel.width - 200 - 48
                            spacing: 14

                            PaneHeading {
                                title: "Browsing"
                                subtitle: "Startup behaviour and the services that answer your address bar."
                            }

                            Text {
                                text: "START PAGE"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                            }

                            RowItem {
                                title: "Homepage"
                                subtitle: "Leave empty to show the Kestrel start page."

                                Rectangle {
                                    width: 260
                                    height: 32
                                    radius: Theme.tokens.radiusMd
                                    color: Theme.tokens.field
                                    border.width: 1
                                    border.color: homepageField.activeFocus
                                        ? Theme.tokens.accent : Theme.tokens.border

                                    TextField {
                                        id: homepageField
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        padding: 0
                                        verticalAlignment: TextInput.AlignVCenter
                                        placeholderText: "https://example.org"
                                        placeholderTextColor: Theme.tokens.textMuted
                                        color: Theme.tokens.textPrimary
                                        font.family: Theme.tokens.fontFamily
                                        font.pixelSize: Theme.tokens.fontSizeSm
                                        background: null
                                        text: Settings.setting("homepage")
                                        onEditingFinished: {
                                            if (!Settings.set("homepage", text))
                                                Controller.showToast("That homepage is not valid");
                                        }
                                    }
                                }
                            }

                            RowItem {
                                title: "Restore session"
                                subtitle: "Reopen the tabs from the last session at launch."
                                Toggle {
                                    checked: Settings.setting("restoreSession")
                                    onToggled: Settings.set("restoreSession", checked)
                                }
                            }

                            RowItem {
                                title: "Focus the address bar on new tabs"
                                subtitle: "Start typing immediately after opening a tab."
                                Toggle {
                                    checked: Settings.setting("newTabFocusAddressBar")
                                    onToggled: Settings.set("newTabFocusAddressBar", checked)
                                }
                            }

                            Text {
                                text: "SEARCH PROVIDER"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                                Layout.topMargin: 6
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 8

                                Repeater {
                                    model: Search.providers

                                    delegate: Rectangle {
                                        required property var modelData

                                        width: providerLabel.implicitWidth + 26
                                        height: 32
                                        radius: Theme.tokens.radiusPill
                                        color: Search.activeProviderId === modelData.id
                                            ? Theme.tokens.accent : Theme.tokens.surface
                                        border.width: 1
                                        border.color: Search.activeProviderId === modelData.id
                                            ? Theme.tokens.accent : Theme.tokens.border

                                        Text {
                                            id: providerLabel
                                            anchors.centerIn: parent
                                            text: modelData.name
                                            color: Search.activeProviderId === modelData.id
                                                ? Theme.tokens.onAccent : Theme.tokens.textPrimary
                                            font.family: Theme.tokens.fontFamily
                                            font.pixelSize: Theme.tokens.fontSizeSm
                                            font.weight: Theme.tokens.fontWeightMedium
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: Search.setActiveProvider(modelData.id)
                                        }
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                text: "Search queries are sent only when you submit them. Kestrel does not request remote suggestions in this build."
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    // ------------------------------------------------- Privacy
                    Flickable {
                        clip: true
                        contentHeight: privacyColumn.height + 44
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: privacyColumn
                            x: 24
                            y: 20
                            width: panel.width - 200 - 48
                            spacing: 14

                            PaneHeading {
                                title: "Privacy"
                                subtitle: "Permissions and local storage. Nothing here is synced off this machine."
                            }

                            Text {
                                text: "SITE PERMISSIONS"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                            }

                            RowItem {
                                title: "Stored decisions"
                                subtitle: Permissions.storedCount === 0
                                    ? "No site has a remembered permission. Every request asks first."
                                    : Permissions.storedCount + " remembered site permission"
                                      + (Permissions.storedCount === 1 ? "" : "s") + "."

                                TextButton {
                                    text: "Clear all"
                                    destructive: true
                                    compact: true
                                    enabled: Permissions.storedCount > 0
                                    onClicked: {
                                        if (Permissions.clearAll())
                                            Controller.showToast("Stored permissions cleared");
                                    }
                                }
                            }

                            Text {
                                text: "DOWNLOADS"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                                Layout.topMargin: 6
                            }

                            RowItem {
                                title: "Download folder"
                                subtitle: Settings.setting("downloadDirectory") === ""
                                    ? Downloads.downloadDirectory()
                                    : Settings.setting("downloadDirectory")

                                Row {
                                    spacing: 6
                                    TextButton {
                                        text: "Choose"
                                        compact: true
                                        onClicked: folderDialog.open()
                                    }
                                    TextButton {
                                        text: "Open"
                                        icon: "folder"
                                        compact: true
                                        onClicked: Downloads.openDirectory()
                                    }
                                }
                            }

                            Text {
                                text: "STORAGE"
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                font.weight: Theme.tokens.fontWeightSemibold
                                font.letterSpacing: 0.9
                                Layout.topMargin: 6
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                radius: Theme.tokens.radiusMd
                                color: Theme.tokens.surface
                                border.width: 1
                                border.color: Theme.tokens.border
                                implicitHeight: storageColumn.implicitHeight + 24

                                ColumnLayout {
                                    id: storageColumn
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 3

                                    Text {
                                        text: "Profile data"
                                        color: Theme.tokens.textPrimary
                                        font.family: Theme.tokens.fontFamily
                                        font.pixelSize: Theme.tokens.fontSizeSm
                                        font.weight: Theme.tokens.fontWeightMedium
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: StoragePath
                                        color: Theme.tokens.textMuted
                                        font.family: Theme.tokens.fontMono
                                        font.pixelSize: Theme.tokens.fontSizeXs
                                        elide: Text.ElideMiddle
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "Theme overrides: /themes  ·  Layout overrides: /layouts"
                                        color: Theme.tokens.textMuted
                                        font.family: Theme.tokens.fontFamily
                                        font.pixelSize: Theme.tokens.fontSizeXs
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }
                    }

                    // ------------------------------------------------- Profiles
                    Flickable {
                        clip: true
                        contentHeight: profilesColumn.height + 44
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: profilesColumn
                            x: 24
                            y: 20
                            width: panel.width - 200 - 48
                            spacing: 14

                            PaneHeading {
                                title: "Profiles"
                                subtitle: "Each profile keeps its own database, cookies, cache and WebEngine storage."
                            }

                            Rectangle {
                                visible: Profiles.requiresRestart
                                Layout.fillWidth: true
                                implicitHeight: restartLabel.implicitHeight + 20
                                radius: Theme.tokens.radiusMd
                                color: Qt.rgba(Theme.tokens.warning.r, Theme.tokens.warning.g,
                                               Theme.tokens.warning.b, 0.12)
                                border.width: 1
                                border.color: Qt.rgba(Theme.tokens.warning.r, Theme.tokens.warning.g,
                                                      Theme.tokens.warning.b, 0.45)

                                Text {
                                    id: restartLabel
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    text: "Restart Kestrel to switch profiles. Open tabs, cookies and storage are bound to the current profile."
                                    color: Theme.tokens.textPrimary
                                    wrapMode: Text.WordWrap
                                    font.family: Theme.tokens.fontFamily
                                    font.pixelSize: Theme.tokens.fontSizeXs
                                }
                            }

                            Repeater {
                                model: Profiles.profiles

                                delegate: Rectangle {
                                    required property var modelData

                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 62
                                    radius: Theme.tokens.radiusMd
                                    color: Theme.tokens.surface
                                    border.width: 1
                                    border.color: Profiles.activeProfile.id === modelData.id
                                        ? Theme.tokens.accent : Theme.tokens.border

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 12
                                        anchors.rightMargin: 12
                                        spacing: 12

                                        Rectangle {
                                            Layout.preferredWidth: 30
                                            Layout.preferredHeight: 30
                                            radius: 15
                                            color: modelData.avatarColor || Theme.tokens.accent

                                            Text {
                                                anchors.centerIn: parent
                                                text: String(modelData.name || "?").charAt(0).toUpperCase()
                                                color: Theme.tokens.onAccent
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeSm
                                                font.weight: Theme.tokens.fontWeightSemibold
                                            }
                                        }

                                        Column {
                                            Layout.fillWidth: true
                                            spacing: 1

                                            Text {
                                                text: modelData.name
                                                color: Theme.tokens.textPrimary
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeBase
                                                font.weight: Theme.tokens.fontWeightMedium
                                            }

                                            Text {
                                                text: Profiles.activeProfile.id === modelData.id
                                                    ? "Active profile" : "Available"
                                                color: Profiles.activeProfile.id === modelData.id
                                                    ? Theme.tokens.success : Theme.tokens.textMuted
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeXs
                                            }
                                        }

                                        TextButton {
                                            text: Profiles.activeProfile.id === modelData.id
                                                ? "In use" : "Use"
                                            compact: true
                                            enabled: Profiles.activeProfile.id !== modelData.id
                                            onClicked: {
                                                if (Profiles.selectProfile(modelData.id))
                                                    Controller.showToast("Restart to use this profile");
                                            }
                                        }
                                    }
                                }
                            }

                            RowItem {
                                title: "Create a profile"
                                subtitle: "A fresh profile starts with no history, bookmarks or sign-ins."
                                TextButton {
                                    text: "New profile"
                                    icon: "plus"
                                    compact: true
                                    onClicked: profileDialog.open()
                                }
                            }
                        }
                    }

                    // ------------------------------------------------- Engines
                    Flickable {
                        clip: true
                        contentHeight: enginesColumn.height + 44
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: enginesColumn
                            x: 24
                            y: 20
                            width: panel.width - 200 - 48
                            spacing: 14

                            PaneHeading {
                                title: "Engines"
                                subtitle: "Rendering engines are adapters behind a common page contract. Features are only offered when the engine reports them."
                            }

                            Repeater {
                                model: Engines.engines

                                delegate: Rectangle {
                                    required property var modelData

                                    Layout.fillWidth: true
                                    implicitHeight: engineColumn.implicitHeight + 24
                                    radius: Theme.tokens.radiusMd
                                    color: Theme.tokens.surface
                                    border.width: 1
                                    border.color: modelData.active
                                        ? Theme.tokens.accent : Theme.tokens.border

                                    ColumnLayout {
                                        id: engineColumn
                                        anchors.fill: parent
                                        anchors.margins: 12
                                        spacing: 6

                                        RowLayout {
                                            Layout.fillWidth: true

                                            Text {
                                                text: modelData.name
                                                color: Theme.tokens.textPrimary
                                                font.family: Theme.tokens.fontFamily
                                                font.pixelSize: Theme.tokens.fontSizeMd
                                                font.weight: Theme.tokens.fontWeightSemibold
                                                Layout.fillWidth: true
                                            }

                                            Rectangle {
                                                width: statusLabel.implicitWidth + 14
                                                height: 20
                                                radius: 10
                                                color: modelData.available
                                                    ? Qt.rgba(Theme.tokens.success.r,
                                                              Theme.tokens.success.g,
                                                              Theme.tokens.success.b, 0.14)
                                                    : Qt.rgba(Theme.tokens.danger.r,
                                                              Theme.tokens.danger.g,
                                                              Theme.tokens.danger.b, 0.12)

                                                Text {
                                                    id: statusLabel
                                                    anchors.centerIn: parent
                                                    text: modelData.available
                                                        ? (modelData.active ? "Active" : "Available")
                                                        : "Unavailable"
                                                    color: modelData.available
                                                        ? Theme.tokens.success : Theme.tokens.danger
                                                    font.family: Theme.tokens.fontFamily
                                                    font.pixelSize: Theme.tokens.fontSizeXs
                                                    font.weight: Theme.tokens.fontWeightMedium
                                                }
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.available
                                                ? (modelData.version !== "" ? "Version " + modelData.version
                                                                            : "Ready")
                                                : (modelData.unavailableReason
                                                   || "This engine is not integrated.")
                                            color: modelData.available
                                                ? Theme.tokens.textMuted : Theme.tokens.textSecondary
                                            font.family: Theme.tokens.fontFamily
                                            font.pixelSize: Theme.tokens.fontSizeXs
                                            wrapMode: Text.WordWrap
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: {
                                                var caps = modelData.capabilities || {};
                                                var names = [];
                                                if (caps.javaScript) names.push("JavaScript");
                                                if (caps.downloads) names.push("Downloads");
                                                if (caps.permissions) names.push("Permissions");
                                                if (caps.siteIsolation) names.push("Site isolation");
                                                if (caps.fullScreen) names.push("Full screen");
                                                return names.length > 0 ? names.join("  ·  ")
                                                                        : "No capabilities reported";
                                            }
                                            color: Theme.tokens.textMuted
                                            font.family: Theme.tokens.fontFamily
                                            font.pixelSize: Theme.tokens.fontSizeXs
                                            wrapMode: Text.WordWrap
                                        }

                                        Text {
                                            visible: !modelData.available
                                            Layout.fillWidth: true
                                            text: "Research notes are in docs/GECKO-RESEARCH.md. Kestrel never routes one engine's content through another."
                                            color: Theme.tokens.textMuted
                                            font.family: Theme.tokens.fontFamily
                                            font.pixelSize: Theme.tokens.fontSizeXs
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: "Chromium runs with its standard sandbox and site isolation. This build does not implement a Gecko embedding path."
                                color: Theme.tokens.textMuted
                                font.family: Theme.tokens.fontFamily
                                font.pixelSize: Theme.tokens.fontSizeXs
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }

        IconButton {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 10
            icon: "close"
            tooltip: "Close settings"
            onClicked: Controller.closeSettings()
        }
    }

    FolderDialog {
        id: folderDialog
        title: "Choose a download folder"
        onAccepted: {
            Settings.set("downloadDirectory", selectedFolder.toString());
            Controller.showToast("Download folder updated");
        }
    }

    Dialog {
        id: profileDialog
        title: "New profile"
        modal: true
        anchors.centerIn: parent
        width: 360
        padding: 18

        background: Rectangle {
            color: Theme.tokens.surfaceRaised
            radius: Theme.tokens.radiusLg
            border.width: 1
            border.color: Theme.tokens.border
        }

        contentItem: ColumnLayout {
            spacing: 12

            Text {
                text: "Create a profile"
                color: Theme.tokens.textPrimary
                font.family: Theme.tokens.fontDisplay
                font.pixelSize: Theme.tokens.fontSizeMd
                font.weight: Theme.tokens.fontWeightSemibold
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                radius: Theme.tokens.radiusMd
                color: Theme.tokens.field
                border.width: 1
                border.color: newProfileField.activeFocus
                    ? Theme.tokens.accent : Theme.tokens.border

                TextField {
                    id: newProfileField
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    padding: 0
                    verticalAlignment: TextInput.AlignVCenter
                    placeholderText: "Profile name"
                    placeholderTextColor: Theme.tokens.textMuted
                    color: Theme.tokens.textPrimary
                    font.family: Theme.tokens.fontFamily
                    font.pixelSize: Theme.tokens.fontSizeSm
                    background: null
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                TextButton {
                    text: "Cancel"
                    compact: true
                    onClicked: profileDialog.close()
                }
                TextButton {
                    text: "Create"
                    primary: true
                    compact: true
                    onClicked: {
                        if (Profiles.createProfile(newProfileField.text)) {
                            newProfileField.text = "";
                            profileDialog.close();
                            Controller.showToast("Profile created");
                        } else {
                            Controller.showToast("Could not create the profile");
                        }
                    }
                }
            }
        }
    }

    component PaneHeading: ColumnLayout {
        property string title: ""
        property string subtitle: ""

        Layout.fillWidth: true
        spacing: 4

        Text {
            text: parent.title
            color: Theme.tokens.textPrimary
            font.family: Theme.tokens.fontDisplay
            font.pixelSize: Theme.tokens.fontSizeLg
            font.weight: Theme.tokens.fontWeightSemibold
        }

        Text {
            Layout.fillWidth: true
            text: parent.subtitle
            color: Theme.tokens.textMuted
            font.family: Theme.tokens.fontFamily
            font.pixelSize: Theme.tokens.fontSizeSm
            wrapMode: Text.WordWrap
            lineHeight: 1.3
        }
    }

    component RowItem: Item {
        id: rowItem

        property string title: ""
        property string subtitle: ""
        default property alias control: controlSlot.data

        Layout.fillWidth: true
        implicitHeight: Math.max(46, labels.implicitHeight + 12)

        Column {
            id: labels
            anchors.left: parent.left
            anchors.right: controlSlot.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Text {
                width: parent.width
                text: rowItem.title
                color: Theme.tokens.textPrimary
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeBase
                font.weight: Theme.tokens.fontWeightMedium
            }

            Text {
                width: parent.width
                text: rowItem.subtitle
                color: Theme.tokens.textMuted
                font.family: Theme.tokens.fontFamily
                font.pixelSize: Theme.tokens.fontSizeXs
                wrapMode: Text.WordWrap
            }
        }

        Item {
            id: controlSlot
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.tokens.divider
        }
    }
}
