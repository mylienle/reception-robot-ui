import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string message: ""
    signal cancelled()

    anchors.fill: parent
    z: 100

    Rectangle { anchors.fill: parent; color: theme.overlayScrim }

    Rectangle {
        width: 320
        height: content.implicitHeight + 40
        anchors.centerIn: parent
        radius: 10
        color: theme.surface
        border.width: 1
        border.color: theme.borderSubtle

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 20
            spacing: 15

            BusyIndicator {
                running: true
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
            }
            Text {
                text: control.message
                Layout.fillWidth: true
                color: theme.textBody
                font.family: "Open Sans"
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
            PrimaryButton {
                text: "Cancel"
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 150
                Layout.preferredHeight: 40
                onClicked: control.cancelled()
            }
        }
    }
}
