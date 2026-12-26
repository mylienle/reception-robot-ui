import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

Rectangle {
    id: control
    Theme { id: theme }
    property string title: ""
    property string languageLabel: app.language === "vi" ? "Tiếng Việt" : "English"
    implicitHeight: 56
    height: implicitHeight
    radius: 0
    color: theme.primary

    // Centred in the bar, whatever stands beside it.
    Text {
        anchors.centerIn: parent
        width: parent.width - 440
        text: control.title
        color: theme.textOnPrimary
        font.pixelSize: 20
        font.weight: Font.DemiBold
        font.family: "Open Sans"
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 16
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 190
            Layout.preferredHeight: 36
            radius: 5
            color: theme.overlayLight
            border.color: theme.overlayBorder
            Row {
                anchors.fill: parent
                anchors.margins: 3
                Repeater {
                    model: [false, true]
                    Rectangle {
                        readonly property bool selected: setupVm.adminMode === modelData
                        width: parent.width / 2
                        height: parent.height
                        radius: 4
                        color: selected ? theme.surface : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: { app.languageRevision; return app.t(modelData ? "role_admin" : "role_user") }
                            color: parent.selected ? theme.primary : theme.textOnPrimary
                            font.family: "Open Sans"
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        MouseArea { anchors.fill: parent; onClicked: control.ApplicationWindow.window.chooseRole(modelData) }
                    }
                }
            }
        }
        Item { Layout.fillWidth: true }
        Rectangle {
            Layout.preferredWidth: 84
            Layout.preferredHeight: 36
            radius: 5
            color: theme.overlayLight
            border.color: theme.overlayBorder
            Row {
                anchors.centerIn: parent
                spacing: 7
                Item {
                    readonly property int percent: parseInt(app.batteryText) || 0
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 12
                    Rectangle { width: 21; height: 12; radius: 3; color: "transparent"; border.color: theme.textOnPrimary }
                    Rectangle { x: 22; y: 4; width: 2; height: 4; color: theme.textOnPrimary }
                    Rectangle { x: 2; y: 2; width: 17 * Math.min(100, parent.percent) / 100; height: 8; radius: 1; color: parent.percent > 20 ? theme.textOnPrimary : theme.dangerAccent }
                }
                Text { text: app.batteryText; color: theme.textOnPrimary; font.weight: Font.DemiBold; font.family: "Open Sans"; font.pixelSize: 13 }
            }
        }
        Button {
            Layout.preferredWidth: 92
            Layout.preferredHeight: 36
            onClicked: app.toggleLanguage()
            background: Rectangle { radius: 5; color: theme.overlayLight; border.color: theme.overlayBorder }
            contentItem: Text { text: control.languageLabel; color: theme.textOnPrimary; font.pixelSize: 13; font.weight: Font.DemiBold; font.family: "Open Sans"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        }
    }
}
