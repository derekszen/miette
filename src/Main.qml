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
    property bool chatting: false
    property bool unread: false
    onMenuOpenChanged: if (!chatting) desktop.setMenuVisible(menuOpen)
    onActiveChanged: if (!active) menuOpen = false

    function showChat(open: bool): void {
        menuOpen = false
        chatting = open
        desktop.setChatVisible(open)
        if (open) {
            unread = false
            panel.focusEditor()
        } else {
            media.cancel()
            if (!chat.busy) media.discard()
        }
    }
    function pet(): void {
        menuOpen = false
        backend.tap(90)
    }
    function switchSide(): void {
        menuOpen = false
        desktop.switchSide()
    }

    Shortcut { sequence: "?"; enabled: !win.chatting; onActivated: win.menuOpen = !win.menuOpen }
    Shortcut { sequence: "Escape"; onActivated: { if (win.chatting) win.showChat(false); else win.menuOpen = false } }
    Shortcut { sequence: "C"; enabled: !win.chatting; onActivated: win.showChat(true) }
    Shortcut { sequence: "Ctrl+,"; enabled: win.chatting; onActivated: panel.toggleSettings() }
    Shortcut { sequence: "Space"; enabled: !win.chatting; onActivated: win.pet() }
    Shortcut { sequence: "M"; enabled: !win.chatting; onActivated: backend.toggleMute() }
    Shortcut { sequence: "S"; enabled: !win.chatting; onActivated: win.switchSide() }
    Shortcut { sequence: "Q"; enabled: !win.chatting; onActivated: Qt.quit() }

    ChatPanel {
        id: panel
        width: 390; height: 480
        x: desktop.onLeft ? 266 : 0
        visible: win.chatting
        onDismiss: win.showChat(false)
    }
    Item {
        width: win.chatting ? 256 : win.width
        height: win.chatting ? 288 : win.height
        x: win.chatting && !desktop.onLeft ? 400 : 0
        y: win.height - height
        Avatar {
            id: avatar
            anchors.centerIn: parent
            scale: Math.min(parent.width / width, parent.height / height)
            visible: !win.menuOpen
            onChatRequested: win.showChat(!win.chatting)
            onMenuRequested: {
                if (win.chatting) win.showChat(false)
                win.menuOpen = true
            }
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !win.menuOpen && (chat.busy || win.unread)
            text: chat.busy ? qsTr("Thinking…") : qsTr("New reply · C")
            color: theme.accentForeground
            padding: 5
            background: Rectangle { color: theme.accent; radius: theme.radius }
        }
    }

    Timer { id: resetMood; interval: 3100; onTriggered: avatar.expression = "" }
    Connections {
        target: chat
        function onReplied(mood, text) {
            avatar.expression = mood
            resetMood.restart()
            if (!win.chatting) win.unread = true
            if (panel.readAloud && !backend.muted && win.chatting) media.speak(text)
        }
    }
    Connections {
        target: backend
        function onMoodChanged() { if (backend.purring && !media.working) chat.petted() }
        function onMutedChanged() { if (backend.muted) media.silence() }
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
                    Layout.preferredHeight: 34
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
                Choice { text: qsTr("Chat"); key: "C"; onClicked: win.showChat(true) }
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
