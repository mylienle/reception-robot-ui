import QtQuick 2.9
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property string description: ""
    property string value: ""
    implicitHeight: description.length > 0 ? 76 : 60

    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Text { text: control.title; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            Text { visible: control.description.length > 0; text: control.description; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        }
        Text { text: control.value; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 14; horizontalAlignment: Text.AlignRight }
        Text { text: "⌄"; color: theme.primary; font.pixelSize: 18 }
    }
}
