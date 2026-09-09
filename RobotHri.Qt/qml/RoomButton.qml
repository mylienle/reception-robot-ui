import QtQuick 2.9

Item {
    id: control
    Theme { id: theme }
    property string text: ""
    property bool active: false
    property bool enabled: true
    signal clicked()

    implicitWidth: 160
    implicitHeight: 65

    Rectangle {
        anchors.fill: parent
        radius: 20
        color: control.active ? theme.accent : theme.surfaceSelected
        border.width: 1
        border.color: control.active ? theme.accent : theme.borderSelected
    }

    Text {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        text: control.text
        color: control.active ? theme.textOnPrimary : theme.textPrimary
        font.family: "Open Sans"
        font.pixelSize: 15
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: control.enabled
        onClicked: control.clicked()
    }
}
