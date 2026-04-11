import QtQuick
import QtQuick.Controls
import QtQml.Models
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import QGroundControl.FlyView

ColumnLayout {
    spacing: 0.8 * ScreenTools.defaultFontPixelWidth

    property real _verticalMargin: ScreenTools.defaultFontPixelHeight / 2
    property bool allChecksPassed: false

    QGCPalette { id: qgcPal }

    function _handleGroupPassedChanged(index, passed) {
        if (passed) {
            const group = checkListRepeater.itemAt(index)
            group._checked = false
            if (index + 1 < checkListRepeater.count) {
                const nextGroup = checkListRepeater.itemAt(index + 1)
                nextGroup.enabled = true
                nextGroup._checked = true
            }
        }

        let passedAll = true
        for (let indexCheck = 0; indexCheck < checkListRepeater.count; indexCheck++) {
            if (!checkListRepeater.itemAt(indexCheck).passed) {
                passedAll = false
                break
            }
        }
        allChecksPassed = passedAll
    }

    function groupPassedChanged(index, passed) {
        _handleGroupPassedChanged(index, passed)
    }

    RowLayout {
        Layout.fillWidth: true
        height: 1.75 * ScreenTools.defaultFontPixelHeight

        QGCLabel {
            Layout.fillWidth: true
            text: allChecksPassed ? qsTr("(Passed)") : qsTr("Operator Preflight")
            font.pointSize: ScreenTools.mediumFontPointSize
        }

        QGCButton {
            width: 1.2 * ScreenTools.defaultFontPixelHeight
            height: 1.2 * ScreenTools.defaultFontPixelHeight
            Layout.alignment: Qt.AlignVCenter
            onClicked: listModel.reset()

            QGCColoredImage {
                anchors.fill: parent
                source: "/qmlimages/MapSyncBlack.svg"
                color: qgcPal.buttonText
            }
        }
    }

    PreFlightCheckModel {
        id: listModel

        PreFlightCheckGroup {
            name: qsTr("Session and Operator")

            PreFlightCheckButton {
                name: qsTr("Access")
                telemetryTextFailure: qsTr("Operator must be signed in before launch.")
                telemetryFailure: !customPlugin.loggedIn
                allowTelemetryFailureOverride: false
            }

            PreFlightCheckButton {
                name: qsTr("Session folder")
                telemetryTextFailure: qsTr("Start a session before using the station.")
                telemetryFailure: customPlugin.operatorSessionPath === ""
                allowTelemetryFailureOverride: false
            }

            PreFlightCheckButton {
                name: qsTr("Checklist owner")
                manualText: qsTr("Confirm operator, role and mission context are correct.")
            }
        }

        PreFlightCheckGroup {
            name: qsTr("Video and Payload")

            PreFlightCheckButton {
                name: qsTr("Video layout")
                manualText: qsTr("Confirm map/video layout, pop-out window and fullscreen shortcuts are understood.")
            }

            PreFlightCheckButton {
                name: qsTr("Camera mode")
                manualText: qsTr("Confirm whether you are using Mock Camera or real Viewpro bridge.")
            }

            PreFlightCheckButton {
                name: qsTr("Payload response")
                manualText: qsTr("If hardware is connected, verify yaw, pitch, zoom and center respond as expected.")
            }
        }

        PreFlightCheckGroup {
            name: qsTr("Mission and Area")

            PreFlightCheckButton {
                name: qsTr("Mission review")
                manualText: qsTr("Confirm route, geofence, return logic and target area before arm.")
            }

            PreFlightCheckButton {
                name: qsTr("Safety area")
                manualText: qsTr("Confirm launch area is clear, no people or obstacles are inside the path.")
            }

            PreFlightCheckButton {
                name: qsTr("Final authorization")
                manualText: qsTr("Final go/no-go call by responsible operator.")
            }
        }
    }

    Repeater {
        id: checkListRepeater
        model: listModel
    }
}
