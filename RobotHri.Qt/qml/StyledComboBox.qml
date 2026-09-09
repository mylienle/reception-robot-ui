import QtQuick 2.9
import QtQuick.Controls 2.2

ComboBox {
    id: control
    Theme { id: theme }
    font.pixelSize: 15
    font.family: "Segoe UI"
    leftPadding: 14
    rightPadding: 14
    topPadding: 5
    bottomPadding: 5
    background: Rectangle {
        radius: 12
        color: theme.surface
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? theme.accent : theme.border
    }
    contentItem: Text {
        text: control.displayText
        color: theme.textPrimary
        font: control.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
