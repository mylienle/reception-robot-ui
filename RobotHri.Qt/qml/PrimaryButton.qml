import QtQuick 2.9

Item {
    id: control
    Theme { id: theme }
    property string text: ""
    property color fill: theme.primary
    property bool enabled: true
    signal clicked()

    implicitWidth: 120
    implicitHeight: 52

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: !control.enabled ? theme.buttonDisabled : mouse.pressed ? Qt.darker(control.fill, 1.12) : control.fill
    }

    Text {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        text: control.text
        color: theme.textOnPrimary
        font.family: "Open Sans"
        font.pixelSize: 16
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: control.enabled
        onClicked: {
            app.finishTyping()
            control.clicked()
        }
    }
}
