import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

Rectangle {
    id: control
    Theme { id: theme }
    property string title: ""
    property string languageLabel: app.language === "vi" ? "Tiếng Việt" : "English"
    height: 72
    radius: 0
    color: theme.primary

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 16
        spacing: 12

        Item { Layout.preferredWidth: 0 }
        Text {
            text: control.title
            color: theme.textOnPrimary
            font.pixelSize: 22
            font.bold: true
            font.family: "Segoe UI"
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
        Rectangle {
            Layout.preferredWidth: 84
            Layout.preferredHeight: 36
            radius: 5
            color: theme.overlayLight
            border.color: theme.overlayBorder
            Row {
                anchors.centerIn: parent
                spacing: 5
                Text { text: "\uD83D\uDD0B"; font.pixelSize: 13 }
                Text { text: app.batteryText; color: theme.textOnPrimary; font.bold: true; font.pixelSize: 13 }
            }
        }
        Button {
            Layout.preferredWidth: 92
            Layout.preferredHeight: 40
            onClicked: app.toggleLanguage()
            background: Rectangle { radius: 5; color: theme.overlayLight; border.color: theme.overlayBorder }
            contentItem: Text { text: control.languageLabel; color: theme.textOnPrimary; font.pixelSize: 13; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        }
    }
}
