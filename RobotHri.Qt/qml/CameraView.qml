import QtQuick 2.9

// The camera picture in a corner of the map. A tap makes it larger or smaller.
Rectangle {
    id: view
    Theme { id: theme }
    property bool large: false
    color: "#1b2838"
    radius: 12
    border.color: "#ffffff"
    border.width: 2
    clip: true

    Image {
        anchors.fill: parent
        anchors.margins: 2
        visible: cameraVm.available
        source: cameraVm.available ? "image://robotmap/" + cameraVm.imageId : ""
        cache: false
        fillMode: Image.PreserveAspectFit
    }
    Text {
        visible: !cameraVm.available
        anchors.fill: parent
        anchors.margins: 12
        text: { app.languageRevision; return app.t("camera_no_picture") }
        color: "#c5d2e2"
        font.family: "Open Sans"
        font.pixelSize: 13
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
    MouseArea { anchors.fill: parent; onClicked: view.large = !view.large; onWheel: {} }
}
