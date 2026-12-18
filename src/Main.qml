import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 256
    height: 288
    title: "Miette"
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    // Layer-shell needs the anchors before the first native surface is shown.
    Component.onCompleted: {
        desktop.attach(win)
        show()
    }
    property bool menuOpen: false
    onMenuOpenChanged: desktop.setMenuVisible(menuOpen)
    onActiveChanged: if (!active) menuOpen = false

    function pet(): void {
        menuOpen = false
        backend.tap(90)
    }
    function switchSide(): void {
        menuOpen = false
        desktop.switchSide()
    }

    Shortcut { sequence: "?"; onActivated: win.menuOpen = !win.menuOpen }
    Shortcut { sequence: "Escape"; onActivated: win.menuOpen = false }
    Shortcut { sequence: "Space"; onActivated: win.pet() }
    Shortcut { sequence: "M"; onActivated: backend.toggleMute() }
    Shortcut { sequence: "S"; onActivated: win.switchSide() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }

    Avatar {
        anchors.centerIn: parent
        scale: Math.min(win.width / width, win.height / height)
        visible: !win.menuOpen
        onMenuRequested: win.menuOpen = true
    }

    Item {
        anchors.fill: parent
        visible: win.menuOpen
        LayoutMirroring.enabled: Qt.locale(translator.language).textDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: win.menuOpen = false
        }
        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 24
            height: choices.implicitHeight + 20
            color: theme.background
            radius: theme.radius
            border.color: theme.accent
            ColumnLayout {
                id: choices
                anchors.centerIn: parent
                width: parent.width - 20
                spacing: 1
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Image { source: "miette.svg"; sourceSize: Qt.size(30, 30) }
                    Label {
                        text: backend.audioError ? qsTr("No audio output") : win.title
                        font.bold: true
                        color: theme.accent
                    }
                }
                component Choice: ItemDelegate {
                    id: choice
                    required property string key
                    Layout.fillWidth: true
                    Layout.preferredHeight: 39
                    focusPolicy: Qt.NoFocus
                    padding: 8
                    background: Rectangle {
                        radius: Math.min(4, theme.radius)
                        color: choice.hovered ? theme.colors.selection : "transparent"
                    }
                    contentItem: RowLayout {
                        Label { Layout.fillWidth: true; text: choice.text; elide: Text.ElideRight }
                        Label { text: choice.key; color: theme.accent; font.bold: true }
                    }
                }
                Choice { text: qsTr("Pet her head"); key: "Space"; onClicked: win.pet() }
                Choice { text: backend.muted ? qsTr("Unmute") : qsTr("Mute"); key: "M"; onClicked: backend.toggleMute() }
                Choice { text: qsTr("Switch sides"); key: "S"; onClicked: win.switchSide() }
                Choice { text: qsTr("Quit"); key: "Q"; onClicked: Qt.quit() }
                Choice { text: qsTr("Close"); key: "Esc / ?"; onClicked: win.menuOpen = false }
            }
        }
    }
    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        visible: backend.audioError && backend.purring && !backend.muted && !win.menuOpen
        text: qsTr("No audio output")
        padding: 4
        background: Rectangle { color: theme.background; radius: theme.radius }
    }
}
