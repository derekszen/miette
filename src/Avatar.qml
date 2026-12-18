pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: cat
    width: 320
    height: 360
    signal menuRequested()
    signal chatRequested()
    property string expression: ""
    readonly property bool thinking: chat.busy
    readonly property bool speaking: media.speaking
    readonly property bool happy: backend.purring || expression === "happy"
    readonly property bool wink: backend.winking
    readonly property bool hop: backend.hopping || expression === "excited"
    readonly property real gazeX: touch.containsMouse ? (touch.mouseX - 154) / 40 : 0
    readonly property real gazeY: touch.containsMouse ? (touch.mouseY - 180) / 55 : 0
    property real delight: happy ? 1 : 0
    property real tilt: wink ? -6 : thinking ? -5 : expression === "curious" ? 7 : expression === "concerned" ? -7 : gazeX * .7
    Behavior on delight { NumberAnimation { duration: 210; easing.type: Easing.OutQuad } }
    Behavior on tilt { NumberAnimation { duration: 150; easing.type: Easing.OutQuad } }
    property real breath
    property real sway
    property real blink
    property real jump: 0

    component Art: Image {
        width: 320
        height: 360
        sourceSize: Qt.size(width * 2, height * 2)
        mipmap: true
    }

    SequentialAnimation on breath {
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 1640; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: 1640; easing.type: Easing.InOutSine }
    }
    SequentialAnimation on sway {
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 910; easing.type: Easing.InOutSine }
        NumberAnimation { to: -1; duration: 910; easing.type: Easing.InOutSine }
    }
    SequentialAnimation on blink {
        loops: Animation.Infinite
        PropertyAction { value: 1 }
        PauseAnimation { duration: 3910 }
        NumberAnimation { to: .05; duration: 70 }
        NumberAnimation { to: 1; duration: 110 }
    }
    onHopChanged: if (hop) bounce.restart()
    SequentialAnimation {
        id: bounce
        NumberAnimation { target: cat; property: "jump"; to: 5; duration: 70 }
        NumberAnimation { target: cat; property: "jump"; to: -20; duration: 150; easing.type: Easing.OutQuad }
        NumberAnimation { target: cat; property: "jump"; to: 0; duration: 240; easing.type: Easing.OutBounce }
    }

    Rectangle {
        x: 55; y: 329
        width: 211; height: 23; radius: 100
        color: "#493142"
        opacity: .26 + cat.jump / 140
        scale: 1 + cat.jump / 100
    }
    Item {
        y: cat.jump
        Art {
            source: "art/tail.svg"
            transform: Rotation {
                origin.x: 213; origin.y: 311
                angle: cat.sway * (4 + 5 * cat.delight) - (cat.hop ? 12 : 0)
            }
        }
        Art { source: "art/body.svg" }
        Item {
            id: head
            width: 308; height: 260
            y: -3 * cat.breath + cat.delight * (4 + 1.6 * cat.sway)
            rotation: cat.tilt + cat.delight * 4 * cat.sway
            Repeater {
                model: 2
                Art {
                    required property int index
                    readonly property int side: index === 0 ? 1 : -1
                    x: index === 0 ? 0 : -12
                    mirror: index === 1
                    source: "art/ear.svg"
                    transform: Rotation {
                        origin.x: index === 0 ? 73 : 247
                        origin.y: 101
                        angle: side * (cat.delight * (-12 + 6 * cat.sway) - 2 * cat.breath - cat.tilt)
                    }
                }
            }
            Art { source: "art/head.svg" }
            Repeater {
                model: 2
                Item {
                    required property int index
                    readonly property bool shut: cat.happy || (cat.wink && index === 0)
                    x: index === 0 ? 82 : 166
                    y: 150
                    Art {
                        objectName: "eye" + index
                        width: 60; height: 54
                        x: shut ? 0 : cat.gazeX
                        y: shut ? 0 : cat.thinking ? -5 : cat.expression === "concerned" ? 5 : cat.gazeY
                        mirror: index === 1
                        source: shut ? "art/happy.svg" : "art/eye.svg"
                        transform: Scale {
                            origin.y: 29
                            yScale: shut ? 1 : cat.blink
                        }
                    }
                    Rectangle {
                        x: index === 0 ? -1 : 32; y: 46
                        width: 27; height: 12; radius: 6
                        color: "#ff637e"
                        opacity: cat.happy || cat.wink ? .27 : 0
                        Behavior on opacity { NumberAnimation { duration: 200 } }
                    }
                }
            }
            Art {
                x: 134; y: 202
                width: 40; height: 24
                source: cat.hop || cat.wink || (cat.speaking && talk.open) ? "art/smile.svg" : "art/mouth.svg"
                rotation: cat.expression === "concerned" ? 180 : 0
                Timer {
                    id: talk
                    property bool open: false
                    interval: 145; repeat: true; running: cat.speaking
                    onTriggered: open = !open
                }
                scale: cat.happy ? 1.16 : 1
            }
        }
    }

    Repeater {
        model: 3
        Art {
            required property int index
            property real rise
            width: index === 0 ? 38 : 27; height: width
            x: [259, 10, 196][index] + 6 * Math.sin(rise * 6)
            y: [93, 125, 60][index] - 60 * rise
            rotation: index === 1 ? -16 : 14
            source: "art/heart.svg"
            opacity: visible ? Math.sin(rise * Math.PI) : 0
            scale: .6 + rise * .65
            visible: cat.happy || (cat.wink && index === 0)
            SequentialAnimation on rise {
                running: cat.happy || cat.wink
                loops: Animation.Infinite
                PauseAnimation { duration: index * 120 }
                NumberAnimation { from: 0; to: 1; duration: 970; easing.type: Easing.OutSine }
            }
        }
    }

    MouseArea {
        id: touch
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: mouse => backend.stroke(Qt.point(mouse.x, mouse.y))
        onExited: backend.leaveHead()
        onDoubleClicked: mouse => { if (mouse.button === Qt.LeftButton) cat.chatRequested() }
        onPressed: mouse => {
            if (mouse.button === Qt.LeftButton)
                backend.tap(mouse.y)
            else
                cat.menuRequested()
        }
    }
}
