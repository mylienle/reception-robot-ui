import QtQuick 2.9
import QtQuick.Controls 2.2

TextField {
    id: control
    Theme { id: theme }
    font.pixelSize: 15
    font.family: "Segoe UI"
    color: theme.textPrimary
    placeholderTextColor: theme.textMuted
    leftPadding: 14
    rightPadding: 14
    topPadding: 11
    bottomPadding: 11
    background: Rectangle {
        radius: 12
        color: theme.surface
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? theme.accent : theme.border
    }
}
