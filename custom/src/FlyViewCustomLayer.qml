import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import Custom.Widgets

Item {
    property var parentToolInsets                       // These insets tell you what screen real estate is available for positioning the controls in your overlay
    property var totalToolInsets:   _totalToolInsets    // The insets updated for the custom overlay additions
    property var mapControl
    property var pipView: mapControl ? mapControl.pipView : null
    property var videoControl: pipView ? pipView.item2 : null

    readonly property string noGPS:         qsTr("NO GPS")
    readonly property real   indicatorValueWidth:   ScreenTools.defaultFontPixelWidth * 7

    property var    _activeVehicle:         QGroundControl.multiVehicleManager.activeVehicle
    property var    _customPlugin:          customPlugin
    property real   _indicatorDiameter:     ScreenTools.defaultFontPixelWidth * 18
    property real   _indicatorsHeight:      ScreenTools.defaultFontPixelHeight
    property var    _sepColor:              qgcPal.globalTheme === QGCPalette.Light ? Qt.rgba(0,0,0,0.5) : Qt.rgba(1,1,1,0.5)
    property color  _indicatorsColor:       qgcPal.text
    property bool   _isVehicleGps:          _activeVehicle ? _activeVehicle.gps.count.rawValue > 1 && _activeVehicle.gps.hdop.rawValue < 1.4 : false
    property string _altitude:              _activeVehicle ? (isNaN(_activeVehicle.altitudeRelative.value) ? "0.0" : _activeVehicle.altitudeRelative.value.toFixed(1)) + ' ' + _activeVehicle.altitudeRelative.units : "0.0"
    property string _distanceStr:           isNaN(_distance) ? "0" : _distance.toFixed(0) + ' ' + QGroundControl.unitsConversion.appSettingsHorizontalDistanceUnitsString
    property real   _heading:               _activeVehicle   ? _activeVehicle.heading.rawValue : 0
    property real   _distance:              _activeVehicle ? _activeVehicle.distanceToHome.rawValue : 0
    property string _messageTitle:          ""
    property string _messageText:           ""
    property real   _toolsMargin:           ScreenTools.defaultFontPixelWidth * 0.75
    property color  _cardBorder:            qgcPal.windowShadeDark
    property color  _cardTint:              qgcPal.globalTheme === QGCPalette.Light ? Qt.rgba(0.05, 0.10, 0.16, 0.05) : Qt.rgba(1, 1, 1, 0.04)
    property color  _chipNeutral:           qgcPal.globalTheme === QGCPalette.Light ? Qt.rgba(0.08, 0.11, 0.16, 0.08) : Qt.rgba(1, 1, 1, 0.08)
    property string _sessionLabel:          _customPlugin && _customPlugin.operatorSessionPath !== ""
                                                ? _customPlugin.operatorSessionPath.split("/").slice(-1)[0]
                                                : qsTr("No session")

    function secondsToHHMMSS(timeS) {
        var sec_num = parseInt(timeS, 10);
        var hours   = Math.floor(sec_num / 3600);
        var minutes = Math.floor((sec_num - (hours * 3600)) / 60);
        var seconds = sec_num - (hours * 3600) - (minutes * 60);
        if (hours   < 10) {hours   = "0"+hours;}
        if (minutes < 10) {minutes = "0"+minutes;}
        if (seconds < 10) {seconds = "0"+seconds;}
        return hours+':'+minutes+':'+seconds;
    }

    QGCToolInsets {
        id:                     _totalToolInsets
        leftEdgeTopInset:       parentToolInsets.leftEdgeTopInset
        leftEdgeCenterInset:    exampleRectangle.leftEdgeCenterInset
        leftEdgeBottomInset:    parentToolInsets.leftEdgeBottomInset
        rightEdgeTopInset:      Math.max(parentToolInsets.rightEdgeTopInset, operatorPanel.visible ? parent.width - operatorPanel.x : 0)
        rightEdgeCenterInset:   parentToolInsets.rightEdgeCenterInset
        rightEdgeBottomInset:   parent.width - compassBackground.x
        topEdgeLeftInset:       parentToolInsets.topEdgeLeftInset
        topEdgeCenterInset:     compassArrowIndicator.y + compassArrowIndicator.height
        topEdgeRightInset:      Math.max(parentToolInsets.topEdgeRightInset, operatorPanel.visible ? operatorPanel.y + operatorPanel.height : 0)
        bottomEdgeLeftInset:    parentToolInsets.bottomEdgeLeftInset
        bottomEdgeCenterInset:  parentToolInsets.bottomEdgeCenterInset
        bottomEdgeRightInset:   parent.height - attitudeIndicator.y
    }

    // This is an example of how you can use parent tool insets to position an element on the custom fly view layer
    // - we use parent topEdgeLeftInset to position the widget below the toolstrip
    // - we use parent bottomEdgeLeftInset to dodge the virtual joystick if enabled
    // - we use the parent leftEdgeTopInset to size our element to the same width as the ToolStripAction
    // - we export the width of this element as the leftEdgeCenterInset so that the map will recenter if the vehicle flys behind this element
    Rectangle {
        id: exampleRectangle
        visible: false // to see this example, set this to true. To view insets, enable the insets viewer FlyView.qml
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: parentToolInsets.topEdgeLeftInset + _toolsMargin
        anchors.bottomMargin: parentToolInsets.bottomEdgeLeftInset + _toolsMargin
        anchors.leftMargin: _toolsMargin
        width: parentToolInsets.leftEdgeTopInset - _toolsMargin
        color: 'red'

        property real leftEdgeCenterInset: visible ? x + width : 0
    }

    Rectangle {
        id:                     operatorPanel
        anchors.top:            parent.top
        anchors.right:          parent.right
        anchors.topMargin:      parentToolInsets.topEdgeRightInset + _toolsMargin
        anchors.rightMargin:    _toolsMargin
        width:                  ScreenTools.defaultFontPixelWidth * 30
        color:                  qgcPal.window
        radius:                 ScreenTools.defaultFontPixelWidth * 0.5
        border.color:           _cardBorder
        border.width:           1
        height:                 operatorColumn.implicitHeight + (_toolsMargin * 2)

        Rectangle {
            anchors.fill: parent
            color: _cardTint
            radius: parent.radius
        }

        ColumnLayout {
            id:                 operatorColumn
            anchors.top:        parent.top
            anchors.left:       parent.left
            anchors.right:      parent.right
            anchors.margins:    _toolsMargin
            spacing:            ScreenTools.defaultFontPixelHeight * 0.5

            RowLayout {
                Layout.fillWidth: true

                QGCLabel {
                    Layout.fillWidth:   true
                    text:               qsTr("Operator Console")
                    font.pointSize:     ScreenTools.largeFontPointSize
                    color:              qgcPal.text
                }

                Rectangle {
                    implicitWidth: statusDot.width + statusText.implicitWidth + ScreenTools.defaultFontPixelWidth * 1.2
                    implicitHeight: statusText.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.55
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Row {
                        anchors.centerIn: parent
                        spacing: ScreenTools.defaultFontPixelWidth * 0.45

                        Rectangle {
                            id: statusDot
                            width: ScreenTools.defaultFontPixelWidth * 0.9
                            height: width
                            radius: width / 2
                            color: _customPlugin && _customPlugin.loggedIn ? qgcPal.colorGreen : qgcPal.colorOrange
                            anchors.verticalCenter: parent.verticalCenter
                        }

                        QGCLabel {
                            id: statusText
                            text: _customPlugin && _customPlugin.loggedIn ? qsTr("Active") : qsTr("Locked")
                            font.pointSize: ScreenTools.smallFontPointSize
                            color: qgcPal.text
                        }
                    }
                }
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Role and session")
                font.pointSize:     ScreenTools.smallFontPointSize
                color:              qgcPal.colorGrey
            }

            RowLayout {
                Layout.fillWidth:   true

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: roleLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.7
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _customPlugin && _customPlugin.adminMode ? qgcPal.colorOrange : qgcPal.colorGreen

                    QGCLabel {
                        id: roleLabel
                        anchors.centerIn: parent
                        text: _customPlugin ? _customPlugin.operatorRole : qsTr("User")
                        color: "white"
                        font.pointSize: ScreenTools.smallFontPointSize
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: sessionBadgeLabel.implicitHeight + ScreenTools.defaultFontPixelHeight * 0.7
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    QGCLabel {
                        id: sessionBadgeLabel
                        anchors.centerIn: parent
                        text: _sessionLabel
                        color: qgcPal.text
                        font.pointSize: ScreenTools.smallFontPointSize
                    }
                }
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               _customPlugin ? _customPlugin.operatorName : qsTr("Operator 1")
                font.pointSize:     ScreenTools.mediumFontPointSize
                color:              qgcPal.text
                wrapMode:           Text.WordWrap
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               _customPlugin ? _customPlugin.authStatus : qsTr("Sign in to unlock the operator console.")
                wrapMode:           Text.WordWrap
                color:              qgcPal.colorGrey
            }

            QGCButton {
                Layout.fillWidth:   true
                text:               qsTr("Lock Session")
                onClicked: {
                    if (_customPlugin) {
                        _customPlugin.logout()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth:   true
                height:             1
                color:              _sepColor
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Camera")
                font.pointSize:     ScreenTools.mediumFontPointSize
                color:              qgcPal.text
            }

            GridLayout {
                Layout.fillWidth:   true
                columns:            3
                rowSpacing:         ScreenTools.defaultFontPixelHeight * 0.4
                columnSpacing:      ScreenTools.defaultFontPixelWidth * 0.5

                Repeater {
                    model: [
                        { label: qsTr("Yaw L"), command: "yaw-left" },
                        { label: qsTr("Pitch Up"), command: "pitch-up" },
                        { label: qsTr("Yaw R"), command: "yaw-right" },
                        { label: qsTr("Zoom -"), command: "zoom-out" },
                        { label: qsTr("Center"), command: "center" },
                        { label: qsTr("Zoom +"), command: "zoom-in" },
                    ]

                    delegate: QGCButton {
                        Layout.fillWidth:   true
                        text:               modelData.label
                        onClicked: {
                            if (_customPlugin) {
                                _customPlugin.triggerCameraCommand(modelData.command)
                            }
                        }
                    }
                }
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               _customPlugin ? _customPlugin.cameraControlStatus : qsTr("Camera bridge pending")
                wrapMode:           Text.WordWrap
                color:              qgcPal.colorGrey
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               _customPlugin && _customPlugin.cameraBridgeConnected
                                        ? qsTr("Bridge connected")
                                        : qsTr("Bridge disconnected")
                color:              _customPlugin && _customPlugin.cameraBridgeConnected
                                        ? qgcPal.colorGreen
                                        : qgcPal.colorOrange
            }

            QGCLabel {
                Layout.fillWidth:   true
                visible:            _customPlugin ? _customPlugin.mockCameraMode : false
                text:               qsTr("Mock camera mode active")
                color:              qgcPal.colorBlue
            }

            RowLayout {
                Layout.fillWidth:   true

                QGCButton {
                    Layout.fillWidth:   true
                    text:               qsTr("Connect")
                    primary:            _customPlugin ? !_customPlugin.cameraBridgeConnected : true
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.connectCameraBridge()
                        }
                    }
                }

                QGCButton {
                    Layout.fillWidth:   true
                    text:               qsTr("Disconnect")
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.disconnectCameraBridge()
                        }
                    }
                }
            }

            QGCLabel {
                Layout.fillWidth:   true
                visible:            _customPlugin ? !_customPlugin.adminMode : true
                text:               qsTr("User mode keeps QGC in a simplified operator workflow.")
                wrapMode:           Text.WordWrap
                color:              qgcPal.colorOrange
            }
        }
    }

    Loader {
        id:                     videoControlsLoader
        anchors.top:            operatorPanel.bottom
        anchors.topMargin:      _toolsMargin
        anchors.right:          parent.right
        anchors.rightMargin:    _toolsMargin
        visible:                QGroundControl.videoManager.hasVideo
        source:                 "qrc:/Custom/qml/QGroundControl/FlyView/FlyViewVideoControls.qml"

        onLoaded: {
            if (item) {
                item.mapControl = mapControl
                item.videoControl = videoControl
                item.pipView = pipView
                item.customPlugin = _customPlugin
            }
        }
    }

    Rectangle {
        id:                     missionPanel
        anchors.top:            videoControlsLoader.visible ? videoControlsLoader.bottom : operatorPanel.bottom
        anchors.topMargin:      _toolsMargin
        anchors.right:          parent.right
        anchors.rightMargin:    _toolsMargin
        width:                  ScreenTools.defaultFontPixelWidth * 30
        color:                  qgcPal.window
        radius:                 ScreenTools.defaultFontPixelWidth * 0.5
        border.color:           _cardBorder
        border.width:           1
        visible:                !!_activeVehicle
        height:                 missionColumn.implicitHeight + (_toolsMargin * 2)

        Rectangle {
            anchors.fill: parent
            color: _cardTint
            radius: parent.radius
        }

        ColumnLayout {
            id:                 missionColumn
            anchors.top:        parent.top
            anchors.left:       parent.left
            anchors.right:      parent.right
            anchors.margins:    _toolsMargin
            spacing:            ScreenTools.defaultFontPixelHeight * 0.45

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Mission Desk")
                font.pointSize:     ScreenTools.largeFontPointSize
            }

            QGCLabel {
                Layout.fillWidth:   true
                text:               qsTr("Flight, checklist and session status at a glance")
                font.pointSize:     ScreenTools.smallFontPointSize
                color:              qgcPal.colorGrey
            }

            GridLayout {
                Layout.fillWidth:   true
                columns:            2
                columnSpacing:      ScreenTools.defaultFontPixelWidth
                rowSpacing:         ScreenTools.defaultFontPixelHeight * 0.35

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: linkTitle.implicitHeight + linkValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: linkTitle
                            text: qsTr("Link")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: linkValue
                            text: _activeVehicle && !_activeVehicle.communicationLost ? qsTr("Online") : qsTr("Link lost")
                            color: _activeVehicle && !_activeVehicle.communicationLost ? qgcPal.colorGreen : qgcPal.colorRed
                            font.pointSize: ScreenTools.defaultFontPointSize
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: vehicleTitle.implicitHeight + vehicleValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: vehicleTitle
                            text: qsTr("Vehicle")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: vehicleValue
                            text: _activeVehicle ? _activeVehicle.vehicleTypeString : qsTr("No vehicle")
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: modeTitle.implicitHeight + modeValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: modeTitle
                            text: qsTr("Mode")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: modeValue
                            text: _activeVehicle ? _activeVehicle.flightMode : qsTr("-")
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: armedTitle.implicitHeight + armedValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: armedTitle
                            text: qsTr("State")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: armedValue
                            text: _activeVehicle && _activeVehicle.armed ? qsTr("Armed") : qsTr("Safe")
                            color: _activeVehicle && _activeVehicle.armed ? qgcPal.colorOrange : qgcPal.colorGreen
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: homeTitle.implicitHeight + homeValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: homeTitle
                            text: qsTr("Home dist")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: homeValue
                            text: _distanceStr
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: checkTitle.implicitHeight + checkValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: checkTitle
                            text: qsTr("Checklist")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: checkValue
                            text: !_activeVehicle ? qsTr("-")
                                : _activeVehicle.checkListState === 1 ? qsTr("Passed")
                                : _activeVehicle.checkListState === 2 ? qsTr("Failed")
                                : qsTr("Not complete")
                            color: !_activeVehicle ? qgcPal.colorGrey
                                : _activeVehicle.checkListState === 1 ? qgcPal.colorGreen
                                : _activeVehicle.checkListState === 2 ? qgcPal.colorRed
                                : qgcPal.colorOrange
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: sessionTitle.implicitHeight + sessionValue.implicitHeight + ScreenTools.defaultFontPixelHeight
                    radius: ScreenTools.defaultFontPixelWidth * 0.4
                    color: _chipNeutral
                    border.color: _cardBorder
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: ScreenTools.defaultFontPixelHeight * 0.45
                        spacing: ScreenTools.defaultFontPixelHeight * 0.15

                        QGCLabel {
                            id: sessionTitle
                            text: qsTr("Session")
                            color: qgcPal.colorGrey
                            font.pointSize: ScreenTools.smallFontPointSize
                        }

                        QGCLabel {
                            id: sessionValue
                            text: _sessionLabel
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true

                QGCButton {
                    Layout.fillWidth: true
                    text: qsTr("Checklist")
                    onClicked: {
                        if (mainWindow && mainWindow.showPreFlightChecklistIfNeeded) {
                            mainWindow.showPreFlightChecklistIfNeeded()
                        }
                    }
                }

                QGCButton {
                    Layout.fillWidth: true
                    text: qsTr("New Session")
                    enabled: _customPlugin && _customPlugin.loggedIn
                    onClicked: {
                        if (_customPlugin) {
                            _customPlugin.startNewSession()
                        }
                    }
                }
            }

            QGCLabel {
                Layout.fillWidth:   true
                wrapMode:           Text.WordWrap
                text: _customPlugin && _customPlugin.mockCameraMode
                    ? qsTr("Payload mode: mock. Good for operator rehearsal and UI testing.")
                    : qsTr("Payload mode: bridge. Connect real hardware when available.")
                color: qgcPal.colorGrey
            }
        }
    }

    //-------------------------------------------------------------------------
    //-- Heading Indicator
    Rectangle {
        id:                         compassBar
        height:                     ScreenTools.defaultFontPixelHeight * 1.5
        width:                      ScreenTools.defaultFontPixelWidth  * 50
        anchors.bottom:             parent.bottom
        anchors.bottomMargin:       _toolsMargin
        color:                      "#DEDEDE"
        radius:                     2
        clip:                       true
        anchors.horizontalCenter:   parent.horizontalCenter
        Repeater {
            model: 720
            QGCLabel {
                function _normalize(degrees) {
                    var a = degrees % 360
                    if (a < 0) a += 360
                    return a
                }
                property int _startAngle: modelData + 180 + _heading
                property int _angle: _normalize(_startAngle)
                anchors.verticalCenter: parent.verticalCenter
                x:              visible ? ((modelData * (compassBar.width / 360)) - (width * 0.5)) : 0
                visible:        _angle % 45 == 0
                color:          "#75505565"
                font.pointSize: ScreenTools.smallFontPointSize
                text: {
                    switch(_angle) {
                    case 0:     return "N"
                    case 45:    return "NE"
                    case 90:    return "E"
                    case 135:   return "SE"
                    case 180:   return "S"
                    case 225:   return "SW"
                    case 270:   return "W"
                    case 315:   return "NW"
                    }
                    return ""
                }
            }
        }
    }
    Rectangle {
        id:                         headingIndicator
        height:                     ScreenTools.defaultFontPixelHeight
        width:                      ScreenTools.defaultFontPixelWidth * 4
        color:                      qgcPal.windowShadeDark
        anchors.top:                compassBar.top
        anchors.topMargin:          -headingIndicator.height / 2
        anchors.horizontalCenter:   parent.horizontalCenter
        QGCLabel {
            text:                   _heading
            color:                  qgcPal.text
            font.pointSize:         ScreenTools.smallFontPointSize
            anchors.centerIn:       parent
        }
    }
    Image {
        id:                         compassArrowIndicator
        height:                     _indicatorsHeight
        width:                      height
        source:                     "/custom/img/compass_pointer.svg"
        fillMode:                   Image.PreserveAspectFit
        sourceSize.height:          height
        anchors.top:                compassBar.bottom
        anchors.topMargin:          -height / 2
        anchors.horizontalCenter:   parent.horizontalCenter
    }

    Rectangle {
        id:                     compassBackground
        anchors.bottom:         attitudeIndicator.bottom
        anchors.right:          attitudeIndicator.left
        anchors.rightMargin:    -attitudeIndicator.width / 2
        width:                  -anchors.rightMargin + compassBezel.width + (_toolsMargin * 2)
        height:                 attitudeIndicator.height * 0.75
        radius:                 2
        color:                  qgcPal.window

        Rectangle {
            id:                     compassBezel
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin:     _toolsMargin
            anchors.left:           parent.left
            width:                  height
            height:                 parent.height - (northLabelBackground.height / 2) - (headingLabelBackground.height / 2)
            radius:                 height / 2
            border.color:           qgcPal.text
            border.width:           1
            color:                  Qt.rgba(0,0,0,0)
        }

        Rectangle {
            id:                         northLabelBackground
            anchors.top:                compassBezel.top
            anchors.topMargin:          -height / 2
            anchors.horizontalCenter:   compassBezel.horizontalCenter
            width:                      northLabel.contentWidth * 1.5
            height:                     northLabel.contentHeight * 1.5
            radius:                     ScreenTools.defaultFontPixelWidth  * 0.25
            color:                      qgcPal.windowShade

            QGCLabel {
                id:                 northLabel
                anchors.centerIn:   parent
                text:               "N"
                color:              qgcPal.text
                font.pointSize:     ScreenTools.smallFontPointSize
            }
        }

        Image {
            id:                 headingNeedle
            anchors.centerIn:   compassBezel
            height:             compassBezel.height * 0.75
            width:              height
            source:             "/custom/img/compass_needle.svg"
            fillMode:           Image.PreserveAspectFit
            sourceSize.height:  height
            transform: [
                Rotation {
                    origin.x:   headingNeedle.width  / 2
                    origin.y:   headingNeedle.height / 2
                    angle:      _heading
                }]
        }

        Rectangle {
            id:                         headingLabelBackground
            anchors.top:                compassBezel.bottom
            anchors.topMargin:          -height / 2
            anchors.horizontalCenter:   compassBezel.horizontalCenter
            width:                      headingLabel.contentWidth * 1.5
            height:                     headingLabel.contentHeight * 1.5
            radius:                     ScreenTools.defaultFontPixelWidth  * 0.25
            color:                      qgcPal.windowShade

            QGCLabel {
                id:                 headingLabel
                anchors.centerIn:   parent
                text:               _heading
                color:              qgcPal.text
                font.pointSize:     ScreenTools.smallFontPointSize
            }
        }
    }

    Rectangle {
        id:                     attitudeIndicator
        anchors.bottomMargin:   _toolsMargin + parentToolInsets.bottomEdgeRightInset
        anchors.rightMargin:    _toolsMargin
        anchors.bottom:         parent.bottom
        anchors.right:          parent.right
        height:                 ScreenTools.defaultFontPixelHeight * 6
        width:                  height
        radius:                 height * 0.5
        color:                  qgcPal.windowShade

        CustomAttitudeWidget {
            size:               parent.height * 0.95
            vehicle:            _activeVehicle
            showHeading:        false
            anchors.centerIn:   parent
        }
    }
}
