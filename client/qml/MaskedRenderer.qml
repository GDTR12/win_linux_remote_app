import QtQuick

Item {
    id: renderer

    required property var windowModel
    required property url frameSource
    required property string hoveredWindowId
    property real virtualWidth: width
    property real virtualHeight: height

    Image {
        id: sharedFrame

        width: renderer.virtualWidth
        height: renderer.virtualHeight
        source: renderer.frameSource
        asynchronous: false
        cache: false
        visible: false
    }

    Repeater {
        model: renderer.windowModel

        delegate: Item {
            id: visualWindow

            required property string windowId
            required property string title
            required property real sourceX
            required property real sourceY
            required property real sourceWidth
            required property real sourceHeight
            required property real displayX
            required property real displayY
            required property real displayWidth
            required property real displayHeight
            required property real cornerRadius
            required property int zOrder
            required property bool windowVisible
            required property color accentColor

            x: displayX
            y: displayY
            width: displayWidth
            height: displayHeight
            z: zOrder
            visible: windowVisible

            ShaderEffect {
                anchors.fill: parent
                property variant source: sharedFrame
                property real radiusPx: visualWindow.cornerRadius
                property vector2d itemSize: Qt.vector2d(width, height)
                property vector2d sourceOffset: Qt.vector2d(visualWindow.sourceX / renderer.virtualWidth,
                                                            visualWindow.sourceY / renderer.virtualHeight)
                property vector2d sourceScale: Qt.vector2d(visualWindow.sourceWidth / renderer.virtualWidth,
                                                           visualWindow.sourceHeight / renderer.virtualHeight)
                fragmentShader: "qrc:/shaders/roundedmask.frag.qsb"
            }

            Rectangle {
                anchors.fill: parent
                radius: visualWindow.cornerRadius
                color: "transparent"
                border.width: renderer.hoveredWindowId === visualWindow.windowId ? 2 : 1
                border.color: renderer.hoveredWindowId === visualWindow.windowId
                              ? visualWindow.accentColor : "#363f53"
            }
        }
    }
}
