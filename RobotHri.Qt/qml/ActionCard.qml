import QtQuick 2.9

Item {
    id: control
    Theme { id: theme }
    property url iconSource: ""
    property string label: ""
    property int iconSize: 64
    property bool enabled: true
    signal clicked()

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: mouse.pressed ? theme.surfacePressed : theme.surface
        border.width: 1
        border.color: theme.borderSubtle
    }

    Column {
        anchors.centerIn: parent
        spacing: 16
        Image {
            source: control.iconSource
            width: control.iconSize
            height: control.iconSize
            anchors.horizontalCenter: parent.horizontalCenter
            fillMode: Image.PreserveAspectFit
            smooth: true
        }
        Text {
            text: control.label
            anchors.horizontalCenter: parent.horizontalCenter
            color: theme.primary
            font.family: "Open Sans"
            font.pixelSize: 20
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }
    }

    MouseArea { id: mouse; anchors.fill: parent; enabled: control.enabled; onClicked: control.clicked() }
}
