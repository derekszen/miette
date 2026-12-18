pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: panel
    color: theme.background
    border.color: Qt.alpha(theme.accent, .65)
    radius: theme.radius
    LayoutMirroring.enabled: Qt.locale(translator.language).textDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true
    property bool settings: false
    function toggleSettings(): void {
        if (settings) focusEditor()
        else if (!media.working) {
            memory.text = chat.memory
            settings = true
        }
    }
    property bool readAloud: false
    property bool confirmClear: false
    signal dismiss()

    function focusEditor(): void {
        settings = false
        confirmClear = false
        editor.forceActiveFocus()
        transcript.positionViewAtEnd()
    }
    function submit(): void {
        if (media.working || chat.busy || chat.proposal.length) return
        if (chat.send(editor.text, media.preview.toString().length ? media.image() : "")) {
            editor.clear()
            editor.forceActiveFocus()
        }
    }
    Connections {
        target: media
        function onTranscribed(text) {
            editor.text = (editor.text + " " + text).trim()
            editor.forceActiveFocus()
        }
    }
    component SmallButton: Button {
        flat: true
        font.capitalization: Font.MixedCase
        font.pixelSize: 14
        leftPadding: 10; rightPadding: 10
        implicitWidth: contentItem.implicitWidth + 20
        implicitHeight: 38
        Material.roundedScale: theme.radius
        focusPolicy: Qt.NoFocus
    }
    component Hint: Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        font.pixelSize: 13
        color: Qt.alpha(theme.foreground, .76)
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            Image { source: "miette.svg"; sourceSize: Qt.size(34, 34) }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Label { text: "Miette"; font.bold: true; font.pixelSize: 17 }
                Label { text: chat.model; color: theme.accent; font.pixelSize: 12; textFormat: Text.PlainText }
            }
            Item { Layout.fillWidth: true }
            SmallButton {
                objectName: "options"
                text: panel.settings ? qsTr("Back") : qsTr("Options")
                enabled: !media.working
                onClicked: panel.toggleSettings()
            }
            SmallButton { text: qsTr("Close"); onClicked: panel.dismiss() }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Qt.alpha(theme.foreground, .16) }
        ColumnLayout {
            visible: panel.settings
            Layout.fillHeight: true
            Layout.fillWidth: true
            spacing: 4
            Label { text: qsTr("Memory"); font.bold: true; color: theme.accent }
            Hint { text: qsTr("Pinned details and recent chat are saved locally and sent with each request.") }
            TextField {
                id: memory
                Layout.fillWidth: true
                maximumLength: 1500
                placeholderText: qsTr("Name, preferences, projects…")
                onAccepted: { chat.remember(text); panel.focusEditor() }
            }
            SmallButton { text: qsTr("Save memory"); onClicked: { chat.remember(memory.text); panel.focusEditor() } }
            CheckBox {
                text: qsTr("Read replies aloud")
                checked: panel.readAloud
                onClicked: {
                    panel.readAloud = checked
                    if (!checked) media.silence()
                    else if (backend.muted) backend.toggleMute()
                }
            }
            CheckBox {
                text: qsTr("Let Miette start conversations")
                checked: chat.proactive
                onClicked: chat.proactive = checked
            }
            Hint { text: qsTr("Uses model requests after head pats or a 30-minute pause. Off on restart.") }
            Item { Layout.fillHeight: true }
            SmallButton {
                text: panel.confirmClear ? qsTr("Confirm: erase chat and memory") : qsTr("Clear chat and memory")
                onClicked: {
                    if (!panel.confirmClear) { panel.confirmClear = true; return }
                    chat.clear()
                    media.cancel()
                    media.discard()
                    memory.clear()
                    editor.clear()
                    panel.focusEditor()
                }
            }
        }
        ColumnLayout {
            visible: !panel.settings
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 5
            ListView {
                id: transcript
                objectName: "transcript"
                Layout.fillWidth: true; Layout.fillHeight: true
                Layout.minimumHeight: 30
                clip: true
                spacing: 8
                model: chat.messages
                ScrollBar.vertical: ScrollBar {}
                onCountChanged: Qt.callLater(positionViewAtEnd)
                delegate: Rectangle {
                    id: bubble
                    required property var modelData
                    readonly property bool mine: modelData.role === "user"
                    // ListView controls x, so offset the painted bubble instead.
                    transform: Translate { x: bubble.mine !== panel.LayoutMirroring.enabled ? 29 : 0 }
                    width: transcript.width - 34
                    height: body.implicitHeight + 20
                    radius: theme.radius
                    color: mine ? Qt.alpha(theme.accent, .16) : Qt.alpha(theme.foreground, .075)
                    TextEdit {
                        id: body
                        x: 10; y: 10; width: parent.width - 20
                        text: bubble.modelData.text
                        readOnly: true; selectByMouse: true
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        font.pixelSize: 15; color: theme.foreground
                        selectionColor: theme.accent; selectedTextColor: theme.accentForeground
                    }
                }
                footer: Item {
                    width: transcript.width - 12
                    height: chat.busy ? streaming.implicitHeight + 14 : 0
                    onHeightChanged: if (chat.busy) Qt.callLater(transcript.positionViewAtEnd)
                    Label {
                        id: streaming
                        visible: chat.busy
                        width: parent.width
                        y: 7
                        textFormat: Text.PlainText
                        text: chat.draft.replace(/^\[[^\]]*\]\s*/, "") || qsTr("Thinking…")
                        color: theme.accent
                        wrapMode: Text.Wrap
                    }
                }
                Column {
                    visible: transcript.count === 0 && !chat.busy
                    width: parent.width - 36
                    anchors.centerIn: parent
                    spacing: 10
                    Label { width: parent.width; text: qsTr("What’s on your mind?"); font.pixelSize: 21; font.bold: true; color: theme.accent }
                    Label {
                        width: parent.width; wrapMode: Text.Wrap
                        text: qsTr("Ask a question, show me a screen region or ask me to set a timer.")
                    }
                    Label {
                        width: parent.width; wrapMode: Text.Wrap; font.pixelSize: 13; opacity: .7
                        text: qsTr("Recent chat stays on this device and is included in requests to your model.")
                    }
                }
            }
            Hint {
                text: media.problem || chat.error
                visible: text.length > 0
                color: theme.accent
            }
            RowLayout {
                visible: chat.proposal.length > 0
                Hint { text: chat.proposal }
                SmallButton { text: qsTr("Allow"); onClicked: chat.decide(true) }
                SmallButton { text: qsTr("Decline"); onClicked: chat.decide(false) }
            }
            RowLayout {
                visible: media.preview.toString().length > 0 && !chat.busy
                Image { source: media.preview; cache: false; fillMode: Image.PreserveAspectFit; sourceSize: Qt.size(110, 64) }
                Hint { text: qsTr("Included once when you send.") }
                SmallButton { text: qsTr("Remove"); onClicked: media.discard() }
            }
            RowLayout {
                spacing: 1
                SmallButton {
                    text: media.recording ? qsTr("Stop mic") : qsTr("Dictate")
                    enabled: !chat.busy && (!media.working || media.recording)
                    onClicked: media.dictate()
                }
                SmallButton {
                    text: qsTr("Screen region")
                    enabled: !chat.busy && !media.working && !media.preview.toString().length
                    onClicked: media.region()
                }
                Item { Layout.fillWidth: true }
                SmallButton {
                    visible: media.speaking || media.working
                    text: qsTr("Cancel")
                    onClicked: media.cancel()
                }
            }
            RowLayout {
                TextField {
                    id: editor
                    objectName: "composer"
                    Layout.fillWidth: true
                    maximumLength: 16000
                    Material.containerStyle: Material.Filled
                    placeholderText: media.recording ? qsTr("Listening…") : media.working ? qsTr("Working…") : qsTr("Message Miette")
                    onAccepted: panel.submit()
                }
                SmallButton {
                    objectName: "send"
                    id: sendButton
                    background: Rectangle {
                        radius: theme.radius
                        color: sendButton.enabled ? theme.accent : Qt.alpha(theme.foreground, .12)
                        opacity: sendButton.pressed ? .7 : 1
                    }
                    contentItem: Label {
                        text: sendButton.text; font: sendButton.font
                        color: sendButton.enabled ? theme.accentForeground : theme.foreground
                        verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
                    }
                    text: chat.busy ? qsTr("Stop") : qsTr("Send")
                    enabled: chat.busy || (!media.working && !chat.proposal.length && editor.text.trim().length > 0)
                    onClicked: chat.busy ? chat.cancel() : panel.submit()
                }
            }
        }
    }
}
