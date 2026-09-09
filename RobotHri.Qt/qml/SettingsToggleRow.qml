import QtQuick 2.9
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property string description: ""
    property bool checked: false
    property string onText: "On"
    property string offText: "Off"
    signal toggled(bool checked)

    implicitHeight: description.length > 0 ? 76 : 60

    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text { text: control.title; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            Text { visible: control.description.length > 0; text: control.description; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        }
        Rectangle {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 30
            radius: 12
            color: control.checked ? theme.primary : theme.textMuted
            Text { anchors.centerIn: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; text: control.checked ? control.onText : control.offText; color: theme.textOnPrimary; font.family: "Open Sans"; font.pixelSize: 13; font.bold: true }
        }
        Item {
            Layout.preferredWidth: 42
            Layout.preferredHeight: 24
            Rectangle { anchors.fill: parent; radius: 12; color: control.checked ? theme.primary : theme.switchOff }
            Rectangle { width: 18; height: 18; radius: 9; color: theme.surface; anchors.verticalCenter: parent.verticalCenter; x: control.checked ? parent.width - width - 3 : 3 }
            MouseArea { anchors.fill: parent; onClicked: control.toggled(!control.checked) }
        }
    }
}
