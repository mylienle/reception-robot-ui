import QtQuick 2.9

// A light button for tools and settings. "active" fills it, for the chosen one of a group.
Rectangle {
    id: control
    Theme { id: theme }
    property string text: ""
    property color tint: theme.accent
    property bool active: false
    signal clicked()

    implicitWidth: label.implicitWidth + 28
    implicitHeight: 38
    radius: 10
    opacity: enabled ? 1 : 0.4
    color: active ? tint : mouse.pressed ? theme.surfaceHover : theme.surface
    border.width: 1
    border.color: active ? tint : theme.borderSelected

    Text {
        id: label
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        text: control.text
        color: control.active ? theme.textOnPrimary : control.tint
        font.family: "Open Sans"
        font.pixelSize: 13
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    MouseArea { id: mouse; anchors.fill: parent; onClicked: control.clicked() }
}
