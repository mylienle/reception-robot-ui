import QtQuick 2.9
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property int value: 0
    property int minimum: 0
    property int maximum: 100
    property string unit: "%"
    signal valueChangedByUser(int value)

    implicitHeight: 60
    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        Text { text: control.title; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; Layout.fillWidth: true }
        Rectangle {
            Layout.preferredWidth: 158
            Layout.preferredHeight: 40
            radius: 8
            color: "transparent"
            border.color: theme.border
            Row {
                anchors.fill: parent
                Item {
                    width: 48; height: parent.height
                    Text { anchors.centerIn: parent; text: "−"; color: theme.primary; font.pixelSize: 20 }
                    MouseArea { anchors.fill: parent; onClicked: control.valueChangedByUser(Math.max(control.minimum, control.value - 1)) }
                }
                Rectangle { width: 1; height: parent.height; color: theme.border }
                Rectangle { width: 60; height: parent.height; color: theme.primary; Text { anchors.centerIn: parent; text: control.value + control.unit; color: theme.textOnPrimary; font.family: "Open Sans"; font.bold: true; font.pixelSize: 14 } }
                Rectangle { width: 1; height: parent.height; color: theme.border }
                Item {
                    width: 48; height: parent.height
                    Text { anchors.centerIn: parent; text: "+"; color: theme.primary; font.pixelSize: 20 }
                    MouseArea { anchors.fill: parent; onClicked: control.valueChangedByUser(Math.min(control.maximum, control.value + 1)) }
                }
            }
        }
    }
}
