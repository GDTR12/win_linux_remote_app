import QtQuick
import QtQuick.Window

Window {
    id: root

    x: fakeScene.screenX
    y: fakeScene.screenY
    width: fakeScene.virtualWidth
    height: fakeScene.virtualHeight
    visible: true
    title: "MaskedRenderer - virtual remote windows"
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    Connections {
        target: fakeScene.appSwitcher
        function onVisibleChanged() {
            if (fakeScene.appSwitcher.visible) {
                root.raise()
            }
        }
    }

    Shortcut {
        sequence: "Ctrl+Tab"
        context: Qt.ApplicationShortcut
        onActivated: fakeScene.appSwitcher.openFromShortcut()
    }

    Shortcut {
        sequence: "Right"
        context: Qt.ApplicationShortcut
        enabled: fakeScene.appSwitcher.visible
        onActivated: fakeScene.appSwitcher.moveSelection(1)
    }

    Shortcut {
        sequence: "Left"
        context: Qt.ApplicationShortcut
        enabled: fakeScene.appSwitcher.visible
        onActivated: fakeScene.appSwitcher.moveSelection(-1)
    }

    Shortcut {
        sequence: "Return"
        context: Qt.ApplicationShortcut
        enabled: fakeScene.appSwitcher.visible
        onActivated: fakeScene.appSwitcher.activateSelection()
    }

    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        enabled: fakeScene.appSwitcher.visible
        onActivated: fakeScene.appSwitcher.dismiss()
    }

    Shortcut {
        sequence: "L"
        context: Qt.ApplicationShortcut
        onActivated: fakeScene.cycleSimulatedLatency()
    }

    MaskedRenderer {
        id: renderer
        anchors.fill: parent
        windowModel: fakeScene.sceneModel.windowModel
        frameSource: fakeScene.frameSource
        hoveredWindowId: fakeScene.hoveredWindowId
        virtualWidth: fakeScene.virtualWidth
        virtualHeight: fakeScene.virtualHeight
    }

    Rectangle {
        z: 100
        x: 20
        y: 18
        width: statusLabel.width + 32
        height: 54
        radius: 12
        color: "#d91a2230"
        border.color: "#445066"

        Text {
            id: statusLabel
            anchors.centerIn: parent
            text: fakeScene.statusText + "  |  hover " + fakeScene.appSwitcher.dockTriggerDescription
                  + " for apps  |  L: latency  |  space: window motion"
            color: "#e5ebf6"
            font.pixelSize: 14
        }
    }

    Rectangle {
        id: appSwitcher

        z: 200
        x: fakeScene.appSwitcher.panelRect.x
        y: fakeScene.appSwitcher.panelRect.y
        width: fakeScene.appSwitcher.panelRect.width
        height: fakeScene.appSwitcher.panelRect.height
        visible: fakeScene.appSwitcher.visible
        radius: 22
        color: "#f51a2130"
        border.width: 1
        border.color: "#56637b"

        Column {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 14

            Text {
                text: "Remote applications  |  Ctrl+Tab / Left / Right / Enter / Esc"
                color: "#f1f4fb"
                font.pixelSize: 17
                font.bold: true
            }

            Row {
                spacing: 12

                Repeater {
                    model: fakeScene.appSwitcher.windowModel

                    delegate: Rectangle {
                        id: applicationCard

                        required property string windowId
                        required property string title
                        required property bool windowVisible
                        required property color accentColor
                        required property int index

                        width: (appSwitcher.width - 36 - 24) / 3
                        height: 104
                        radius: 14
                        color: cardMouse.containsMouse || index === fakeScene.appSwitcher.currentIndex
                               ? "#354157" : "#242d3e"
                        border.width: index === fakeScene.appSwitcher.currentIndex ? 2 : 1
                        border.color: index === fakeScene.appSwitcher.currentIndex
                                      ? "#f1f4fb" : (windowVisible ? accentColor : "#465066")

                        Rectangle {
                            width: 5
                            height: parent.height - 20
                            x: 10
                            y: 10
                            radius: 3
                            color: parent.accentColor
                            opacity: parent.windowVisible ? 1.0 : 0.35
                        }

                        Column {
                            x: 27
                            y: 17
                            width: parent.width - 38
                            spacing: 12

                            Text {
                                width: parent.width
                                text: title
                                color: "#ecf1fa"
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                font.bold: true
                            }

                            Text {
                                text: windowVisible ? "Visible - click to hide" : "Hidden - click to show"
                                color: windowVisible ? accentColor : "#a7b2c8"
                                font.pixelSize: 12
                            }
                        }

                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: fakeScene.appSwitcher.requestToggleWindow(windowId)
                        }
                    }
                }
            }
        }
    }

    MouseArea {
        id: pointerArea
        anchors.fill: parent
        z: 101
        hoverEnabled: true
        focus: true
        onPressed: mouse => {
            forceActiveFocus()
            fakeScene.beginPointerDrag(mouse.x, mouse.y)
        }
        onPositionChanged: mouse => {
            fakeScene.setPointerPosition(mouse.x, mouse.y)
            if (pressed) {
                fakeScene.updatePointerDrag(mouse.x, mouse.y)
            }
        }
        onReleased: fakeScene.endPointerDrag()
        onCanceled: fakeScene.endPointerDrag()
        onExited: fakeScene.setPointerPosition(-1, -1)
        Keys.onSpacePressed: fakeScene.toggleAnimation()
    }

    Item {
        focus: true
        Keys.onSpacePressed: fakeScene.toggleAnimation()
        Component.onCompleted: forceActiveFocus()
    }
}
