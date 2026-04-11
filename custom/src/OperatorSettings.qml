import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import QGroundControl.AppSettings

SettingsPage {
    id: root

    readonly property var _customPlugin: customPlugin
    readonly property real _fieldSpacing: ScreenTools.defaultFontPixelHeight * 0.5

    QGCPalette { id: qgcPal }

    Rectangle {
        Layout.fillWidth:   true
        visible:            root.sectionFilter === -1 || root.sectionFilter === 0
        color:              qgcPal.window
        radius:             ScreenTools.defaultFontPixelWidth * 0.5
        border.color:       qgcPal.windowShadeDark
        border.width:       1
        Layout.topMargin:   ScreenTools.defaultFontPixelHeight

        ColumnLayout {
            anchors.fill:       parent
            anchors.margins:    ScreenTools.defaultFontPixelHeight
            spacing:            _fieldSpacing

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Operator Session")
                font.pointSize:     ScreenTools.mediumFontPointSize
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Use User mode for daily operators. Switch to Admin only for trusted maintenance and integration work.")
                wrapMode:           Text.WordWrap
                color:              qgcPal.colorGrey
            }

            GridLayout {
                Layout.fillWidth:   true
                columns:            2
                columnSpacing:      ScreenTools.defaultFontPixelWidth
                rowSpacing:         _fieldSpacing

                QGCLabel { text: qsTr("Operator name") }
                QGCTextField {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.operatorName : ""
                    onEditingFinished: {
                        if (_customPlugin) {
                            _customPlugin.setOperatorName(text)
                        }
                    }
                }

                QGCLabel { text: qsTr("Current role") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.operatorRole : qsTr("User")
                }

                QGCLabel { text: qsTr("Operator data root") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.operatorDataRoot : ""
                    wrapMode:           Text.WordWrap
                }

                QGCLabel { text: qsTr("Active session") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.operatorSessionPath : ""
                    wrapMode:           Text.WordWrap
                    color:              qgcPal.colorGrey
                }
            }

            RowLayout {
                Layout.fillWidth:   true

                QGCButton {
                    text:               qsTr("Switch to User")
                    primary:            _customPlugin ? !_customPlugin.adminMode : true
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.activateOperatorMode()
                        }
                    }
                }

                QGCButton {
                    text:               qsTr("Switch to Admin")
                    primary:            _customPlugin ? _customPlugin.adminMode : false
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.activateAdminMode()
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Lock Session")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.logout()
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Open Session Folder")
                    enabled: _customPlugin && _customPlugin.operatorSessionPath !== ""
                    onClicked: {
                        if (_customPlugin && _customPlugin.operatorSessionPath !== "") {
                            Qt.openUrlExternally("file://" + _customPlugin.operatorSessionPath)
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Start New Session")
                    enabled: _customPlugin && _customPlugin.loggedIn
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.startNewSession()
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        Layout.fillWidth:   true
        visible:            root.sectionFilter === -1 || root.sectionFilter === 1
        color:              qgcPal.window
        radius:             ScreenTools.defaultFontPixelWidth * 0.5
        border.color:       qgcPal.windowShadeDark
        border.width:       1

        ColumnLayout {
            anchors.fill:       parent
            anchors.margins:    ScreenTools.defaultFontPixelHeight
            spacing:            _fieldSpacing

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Camera Bridge")
                font.pointSize:     ScreenTools.mediumFontPointSize
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("This stores the payload control endpoint that later will be wired to the Viewpro/Viewlink transport.")
                wrapMode:           Text.WordWrap
                color:              qgcPal.colorGrey
            }

            GridLayout {
                Layout.fillWidth:   true
                columns:            2
                columnSpacing:      ScreenTools.defaultFontPixelWidth
                rowSpacing:         _fieldSpacing

                QGCLabel { text: qsTr("Protocol") }
                QGCComboBox {
                    Layout.fillWidth:   true
                    model:              [qsTr("Viewlink Serial"), qsTr("MAVLink Gimbal"), qsTr("External Bridge"), qsTr("Mock Camera")]
                    currentIndex: {
                        if (!_customPlugin) {
                            return 0
                        }
                        const options = [qsTr("Viewlink Serial"), qsTr("MAVLink Gimbal"), qsTr("External Bridge"), qsTr("Mock Camera")]
                        const index = options.indexOf(_customPlugin.cameraProtocol)
                        return index >= 0 ? index : 0
                    }
                    onActivated: (index) => {
                        if (_customPlugin) {
                            _customPlugin.setCameraProtocol(textAt(index))
                        }
                    }
                }

                QGCLabel { text: qsTr("Endpoint / Port") }
                QGCTextField {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.cameraPort : ""
                    placeholderText:    "/dev/ttyUSB0"
                    onEditingFinished: {
                        if (_customPlugin) {
                            _customPlugin.setCameraPort(text)
                        }
                    }
                }

                QGCLabel { text: qsTr("Baud rate") }
                QGCTextField {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.cameraBaudRate.toString() : "115200"
                    numericValuesOnly:  true
                    onEditingFinished: {
                        if (_customPlugin) {
                            _customPlugin.setCameraBaudRate(Number(text))
                            text = _customPlugin.cameraBaudRate.toString()
                        }
                    }
                }

                QGCLabel { text: qsTr("Last command") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin ? _customPlugin.cameraControlStatus : ""
                    wrapMode:           Text.WordWrap
                }

                QGCLabel { text: qsTr("Bridge state") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin && _customPlugin.cameraBridgeConnected
                                            ? qsTr("Connected")
                                            : qsTr("Disconnected")
                    color:              _customPlugin && _customPlugin.cameraBridgeConnected
                                            ? qgcPal.colorGreen
                                            : qgcPal.colorOrange
                }

                QGCLabel { text: qsTr("Mode") }
                QGCLabel {
                    Layout.fillWidth:   true
                    text:               _customPlugin && _customPlugin.mockCameraMode
                                            ? qsTr("Mock camera enabled")
                                            : qsTr("Real bridge mode")
                    color:              _customPlugin && _customPlugin.mockCameraMode
                                            ? qgcPal.colorBlue
                                            : qgcPal.text
                }
            }

            RowLayout {
                Layout.fillWidth:   true

                QGCButton {
                    text: qsTr("Connect")
                    primary: _customPlugin ? !_customPlugin.cameraBridgeConnected : true
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.connectCameraBridge()
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Disconnect")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.disconnectCameraBridge()
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth:   true

                QGCButton {
                    text: qsTr("Center gimbal")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.triggerCameraCommand("center")
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Zoom in")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.triggerCameraCommand("zoom-in")
                        }
                    }
                }

                QGCButton {
                    text: qsTr("Zoom out")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.triggerCameraCommand("zoom-out")
                        }
                    }
                }
            }
        }
    }
}
