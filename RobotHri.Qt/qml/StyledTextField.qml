import QtQuick 2.9
import QtQuick.Controls 2.2

TextField {
    id: control
    Theme { id: theme }
    font.pixelSize: 15
    font.family: "Segoe UI"
    color: theme.textPrimary
    // Qt 5.9 TextField has no placeholderTextColor property.
    placeholderText: ""
    property alias hintText: hint.text
    leftPadding: 14
    rightPadding: 14
    topPadding: 11
    bottomPadding: 11
    Text {
        id: hint
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: control.leftPadding
        anchors.rightMargin: control.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: control.text.length === 0 && control.preeditText.length === 0 && text.length > 0
        color: theme.textMuted
        font: control.font
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 12
        color: theme.surface
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? theme.accent : theme.border
    }
}
