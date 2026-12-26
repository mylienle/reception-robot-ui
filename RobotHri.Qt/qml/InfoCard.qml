import QtQuick 2.9

// One value with its title, for a row of values in a card.
Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property string value: ""
    property color valueColor: theme.textPrimary

    implicitHeight: 54

    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Text {
            width: parent.width
            text: control.title
            color: theme.textMuted
            font.family: "Open Sans"
            font.pixelSize: 11
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: control.value
            color: control.valueColor
            font.family: "Open Sans"
            font.pixelSize: 15
            font.weight: Font.DemiBold
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 10
        }
    }
}
