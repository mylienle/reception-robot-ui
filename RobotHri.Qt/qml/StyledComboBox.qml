import QtQuick 2.9
import QtQuick.Controls 2.2

ComboBox {
    id: control
    Theme { id: theme }
    font.pixelSize: 15
    font.family: "Segoe UI"
    leftPadding: 14
    rightPadding: 34
    topPadding: 5
    bottomPadding: 5
    background: Rectangle {
        radius: 12
        color: theme.surface
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? theme.accent : theme.border
    }
    indicator: Canvas {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        height: 8
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.strokeStyle = theme.textMuted
            ctx.lineWidth = 2
            ctx.beginPath()
            ctx.moveTo(1, 1)
            ctx.lineTo(6, 6)
            ctx.lineTo(11, 1)
            ctx.stroke()
        }
    }
    contentItem: Text {
        text: control.displayText
        color: theme.textPrimary
        font: control.font
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
