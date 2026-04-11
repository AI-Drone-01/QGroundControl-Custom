import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

Item {
    id: root

    required property Item overlayParent
    required property var mainWindow

    parent: overlayParent
    anchors.fill: overlayParent
    z: 100000
    visible: customPlugin && !customPlugin.loggedIn

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0.04, 0.06, 0.08, 0.78)
    }

    Rectangle {
        id: loginCard
        anchors.centerIn: parent
        width: Math.min(parent.width * 0.34, ScreenTools.defaultFontPixelWidth * 42)
        color: qgcPal.window
        radius: ScreenTools.defaultFontPixelWidth
        border.color: qgcPal.windowShadeDark
        border.width: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: ScreenTools.defaultFontPixelHeight
            spacing: ScreenTools.defaultFontPixelHeight * 0.7

            QGCColoredImage {
                Layout.alignment: Qt.AlignHCenter
                source: "/res/QGCLogoFull.svg"
                width: ScreenTools.defaultFontPixelWidth * 16
                height: ScreenTools.defaultFontPixelHeight * 4
                color: "transparent"
                fillMode: Image.PreserveAspectFit
            }

            QGCLabel {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Operator Sign-In")
                font.pointSize: ScreenTools.largeFontPointSize
            }

            QGCLabel {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("Unlock the station before the operator can work with vehicle, video and mission controls.")
                color: qgcPal.colorGrey
            }

            QGCTextField {
                id: usernameField
                Layout.fillWidth: true
                text: customPlugin ? customPlugin.operatorName : ""
                placeholderText: qsTr("Operator name")
                Component.onCompleted: forceActiveFocus()
                onAccepted: passwordField.forceActiveFocus()
            }

            QGCTextField {
                id: passwordField
                Layout.fillWidth: true
                placeholderText: qsTr("Password")
                echoMode: TextInput.Password
                onAccepted: loginAsUser()
            }

            QGCLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: customPlugin ? customPlugin.authStatus : ""
                color: qgcPal.colorOrange
            }

            RowLayout {
                Layout.fillWidth: true

                QGCButton {
                    Layout.fillWidth: true
                    text: qsTr("Sign In as User")
                    primary: true
                    onClicked: loginAsUser()
                }

                QGCButton {
                    Layout.fillWidth: true
                    text: qsTr("Sign In as Admin")
                    onClicked: loginAsAdmin()
                }
            }

            QGCLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Temporary local credentials are configured in the custom build and should be replaced before field use.")
                color: qgcPal.colorGrey
            }
        }

        implicitHeight: childrenRect.height + ScreenTools.defaultFontPixelHeight * 2
    }

    QGCPalette {
        id: qgcPal
        colorGroupEnabled: true
    }

    function finalizeLogin(adminRequested) {
        if (!customPlugin) {
            return
        }

        const success = customPlugin.login(usernameField.text, passwordField.text, adminRequested)
        if (success) {
            passwordField.text = ""
        } else {
            passwordField.selectAll()
            passwordField.forceActiveFocus()
        }
    }

    function loginAsUser() {
        finalizeLogin(false)
    }

    function loginAsAdmin() {
        finalizeLogin(true)
    }
}
