import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

Item {
    id: control
    Theme { id: theme }
    property string title: ""
    property string description: ""
    property real value: 0
    property real minimum: 0
    property real maximum: 100
    property string unit: ""
    property int decimals: 0
    signal valueChangedByUser(real value)

    implicitHeight: description.length > 0 ? 112 : 92
    Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: theme.border }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 3
        Text { text: control.title; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; font.bold: true; Layout.fillWidth: true }
        Text { visible: control.description.length > 0; text: control.description; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        RowLayout {
            Layout.fillWidth: true
            Text { text: Number(control.value).toFixed(control.decimals) + control.unit; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 13; Layout.preferredWidth: 64 }
            Slider { from: control.minimum; to: control.maximum; value: control.value; Layout.fillWidth: true; onMoved: control.valueChangedByUser(value) }
            Text { text: Number(control.maximum).toFixed(control.decimals) + control.unit; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; Layout.preferredWidth: 48; horizontalAlignment: Text.AlignRight }
        }
    }
}
