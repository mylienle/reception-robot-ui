import QtQuick 2.9
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string pageId: "main"
    property url iconSource: ""
    property bool expanded: false
    property string text: ""
    property bool opensPage: true
    signal clicked()

    Layout.fillWidth: true
    Layout.preferredHeight: 56

    Image {
        source: control.iconSource
        width: 28
        height: 20
        anchors.verticalCenter: parent.verticalCenter
        x: control.expanded ? 16 : (parent.width - width) / 2
        visible: source !== ""
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
    Text {
        visible: control.expanded
        text: control.text
        anchors.verticalCenter: parent.verticalCenter
        x: 58
        color: theme.textOnPrimary
        font.family: "Open Sans"
        font.pixelSize: 14
        elide: Text.ElideRight
        width: parent.width - x - 12
    }
    MouseArea { anchors.fill: parent; onClicked: { if (control.opensPage) app.page = control.pageId; control.clicked() } }
}
