import QtQuick 2.9

Item {
    id: control
    Theme { id: theme }
    property string text: ""
    property bool active: false
    property int fontSize: 15
    property int cornerRadius: 20
    property int textMargin: 12
    property bool enabled: true
    signal clicked()

    implicitWidth: 160
    implicitHeight: 65

    Rectangle {
        anchors.fill: parent
        radius: control.cornerRadius
        color: control.active ? theme.accent : mouse.pressed ? theme.surfaceHover : theme.surface
        border.width: 1
        border.color: control.active ? theme.accent : theme.borderSelected
    }

    Text {
        anchors.fill: parent
        anchors.leftMargin: control.textMargin
        anchors.rightMargin: control.textMargin
        text: control.text
        color: control.active ? theme.textOnPrimary : theme.textPrimary
        font.family: "Open Sans"
        font.pixelSize: control.fontSize
        font.weight: Font.DemiBold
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
