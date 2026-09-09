import QtQuick 2.9
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property string value: "—"
    implicitHeight: 48
    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        Text { text: control.title; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 14; Layout.fillWidth: true }
        Text { text: control.value; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; horizontalAlignment: Text.AlignRight; elide: Text.ElideLeft }
    }
}
