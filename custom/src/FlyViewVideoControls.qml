import QtQuick
import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

Rectangle {
    id: root

    property var mapControl
    property var videoControl
    property var pipView
    property var customPlugin

    color: qgcPal.window
    radius: ScreenTools.defaultFontPixelWidth * 0.5
    border.color: qgcPal.windowShadeDark
    border.width: 1

    width: ScreenTools.defaultFontPixelWidth * 26
    height: controlsColumn.implicitHeight + ScreenTools.defaultFontPixelHeight * 1.5

    readonly property bool _hasVideo: QGroundControl.videoManager.hasVideo
    readonly property bool _recording: QGroundControl.videoManager.recording
    readonly property bool _fullScreen: QGroundControl.videoManager.fullScreen
    readonly property bool _videoInWindow: videoControl && videoControl.pipState.state === videoControl.pipState.windowState
    readonly property bool _videoIsPip: videoControl && videoControl.pipState.state === videoControl.pipState.pipState
    readonly property bool _mapIsFull: mapControl && mapControl.pipState.state === mapControl.pipState.fullState
    readonly property bool _shortcutsEnabled: visible && customPlugin && customPlugin.loggedIn

    QGCPalette {
        id: qgcPal
        colorGroupEnabled: true
    }

    function togglePopOut() {
        if (!videoControl || !videoControl.pipState) {
            return
        }
        videoControl.pipState.state = _videoInWindow
            ? videoControl.pipState.pipState
            : videoControl.pipState.windowState
    }

    function toggleFullScreen() {
        if (!_hasVideo) {
            return
        }
        QGroundControl.videoManager.fullScreen = !QGroundControl.videoManager.fullScreen
    }

    function swapMapVideo() {
        if (pipView && pipView._swapPip) {
            pipView._swapPip()
        }
    }

    function toggleRecording() {
        if (!_hasVideo) {
            return
        }
        if (_recording) {
            QGroundControl.videoManager.stopRecording()
        } else {
            QGroundControl.videoManager.startRecording()
        }
    }

    function sendCamera(command) {
        if (customPlugin && customPlugin.loggedIn) {
            customPlugin.triggerCameraCommand(command)
        }
    }

    Shortcut {
        sequence: "Ctrl+Shift+V"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled && _hasVideo
        onActivated: togglePopOut()
    }

    Shortcut {
        sequence: "Ctrl+Shift+F"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled && _hasVideo
        onActivated: toggleFullScreen()
    }

    Shortcut {
        sequence: "Ctrl+Shift+S"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled && _hasVideo
        onActivated: swapMapVideo()
    }

    Shortcut {
        sequence: "Ctrl+Shift+R"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled && _hasVideo
        onActivated: toggleRecording()
    }

    Shortcut {
        sequence: "Alt+Left"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("yaw-left")
    }

    Shortcut {
        sequence: "Alt+Right"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("yaw-right")
    }

    Shortcut {
        sequence: "Alt+Up"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("pitch-up")
    }

    Shortcut {
        sequence: "Alt+Down"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("pitch-down")
    }

    Shortcut {
        sequence: "Alt+="
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("zoom-in")
    }

    Shortcut {
        sequence: "Alt+-"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("zoom-out")
    }

    Shortcut {
        sequence: "Alt+C"
        context: Qt.ApplicationShortcut
        enabled: _shortcutsEnabled
        onActivated: sendCamera("center")
    }

    ColumnLayout {
        id: controlsColumn
        anchors.fill: parent
        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.75
        spacing: ScreenTools.defaultFontPixelHeight * 0.5

        QGCLabel {
            Layout.fillWidth: true
            text: qsTr("Video Window")
            font.pointSize: ScreenTools.defaultFontPointSize
        }

        QGCLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: !_hasVideo
                    ? qsTr("No live video stream detected.")
                    : _videoInWindow
                        ? qsTr("Video is detached and can be moved to a second monitor.")
                        : _fullScreen
                            ? qsTr("Video is in fullscreen mode.")
                            : _videoIsPip
                                ? qsTr("Video is in picture-in-picture mode.")
                                : qsTr("Video is docked in the main view.")
            color: qgcPal.colorGrey
        }

        RowLayout {
            Layout.fillWidth: true

            QGCButton {
                Layout.fillWidth: true
                text: _videoInWindow ? qsTr("Dock Video") : qsTr("Pop Out")
                enabled: _hasVideo
                onClicked: togglePopOut()
            }

            QGCButton {
                Layout.fillWidth: true
                text: _fullScreen ? qsTr("Exit Full") : qsTr("Full Screen")
                enabled: _hasVideo
                onClicked: toggleFullScreen()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            QGCButton {
                Layout.fillWidth: true
                text: qsTr("Swap Map/Video")
                enabled: _hasVideo && pipView
                onClicked: swapMapVideo()
            }

            QGCButton {
                Layout.fillWidth: true
                text: _recording ? qsTr("Stop Rec") : qsTr("Record")
                enabled: _hasVideo
                primary: _recording
                onClicked: toggleRecording()
            }
        }

        QGCLabel {
            Layout.fillWidth: true
            text: _mapIsFull ? qsTr("Main canvas: map") : qsTr("Main canvas: video")
            color: qgcPal.text
        }

        QGCLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Hotkeys: Ctrl+Shift+V pop out, Ctrl+Shift+F fullscreen, Ctrl+Shift+S swap, Ctrl+Shift+R record, Alt+Arrows camera, Alt+= / Alt+- zoom, Alt+C center.")
            color: qgcPal.colorGrey
        }
    }
}
