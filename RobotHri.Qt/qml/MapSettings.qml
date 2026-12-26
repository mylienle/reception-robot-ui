import QtQuick 2.9
import QtQuick.Layouts 1.3

// Settings > map: start and stop the robot, its maps, scan, edit points, camera address.
Column {
    id: page
    Theme { id: theme }
    spacing: 14

    property var dialog
    // The robot loads a map only when it starts.
    readonly property bool mapFixed: robotVm.canStop
    signal scanRequested()
    signal editRequested()

    function text(key) {
        app.languageRevision
        return app.t(key)
    }

    function chooseMap(name) {
        // Keep the B1/B2 picker in step.
        if (name === "b1_lab_map")
            setupVm.mapB1Selected = true
        else if (name === "B2_map")
            setupVm.mapB1Selected = false
        robotVm.chooseMap(name)
    }

    Card {
        width: parent.width
        height: robotRows.implicitHeight + 28
        ColumnLayout {
            id: robotRows
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: page.text("robot_title"); color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; font.weight: Font.DemiBold }
                RobotStateBadge { Layout.fillWidth: true }
                SmallButton {
                    text: page.text("robot_start")
                    active: true
                    tint: theme.scheduleSuccess
                    enabled: robotVm.canStart && robotVm.maps.indexOf(robotVm.chosenMap) >= 0
                    onClicked: robotVm.start()
                }
                SmallButton {
                    text: page.text("robot_stop")
                    tint: theme.dangerAccent
                    enabled: robotVm.canStop
                    onClicked: page.dialog.ask(page.text(robotVm.scanning && !robotVm.scanSaved ? "scan_stop_question" : "robot_stop_question"), [
                        { text: page.text("common_back") },
                        { text: page.text("robot_stop"), danger: true, run: function() { robotVm.stop() } }
                    ])
                }
            }
            Text {
                visible: text.length > 0
                Layout.fillWidth: true
                text: robotVm.state === "offline" ? "" : robotVm.message
                color: theme.textMuted
                font.family: "Open Sans"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }

    Card {
        width: parent.width
        height: mapRows.implicitHeight + 28
        ColumnLayout {
            id: mapRows
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { Layout.fillWidth: true; text: page.text("maps_title"); color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
                SmallButton {
                    text: page.text("points_edit")
                    onClicked: page.editRequested()
                }
                SmallButton {
                    text: page.text("scan_new")
                    active: true
                    enabled: robotVm.canStart || robotVm.scanning
                    onClicked: page.scanRequested()
                }
            }
            Text {
                visible: robotVm.maps.length === 0 || page.mapFixed
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: page.text(robotVm.maps.length === 0 ? "maps_none" : "maps_fixed")
                color: theme.textMuted
                font.family: "Open Sans"
                font.pixelSize: 13
            }
            Repeater {
                model: robotVm.maps
                Rectangle {
                    readonly property bool chosen: modelData === robotVm.chosenMap
                    Layout.fillWidth: true
                    Layout.preferredHeight: 44
                    radius: 10
                    color: chosen ? theme.surfacePressed : theme.surface
                    border.color: chosen ? theme.accent : theme.border
                    MouseArea { anchors.fill: parent; enabled: !page.mapFixed; onClicked: page.chooseMap(modelData) }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 6
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: 14; Layout.preferredHeight: 14; radius: 7
                            color: theme.surface
                            border.color: theme.accent
                            Rectangle { visible: chosen; anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: theme.accent }
                        }
                        Text { Layout.fillWidth: true; text: modelData; color: theme.textBody; font.family: "Open Sans"; font.pixelSize: 14; elide: Text.ElideRight }
                        SmallButton {
                            visible: modelData !== "b1_lab_map" && modelData !== "B2_map"
                            Layout.preferredHeight: 32
                            text: page.text("map_delete")
                            tint: theme.dangerAccent
                            enabled: robotVm.canStart
                            onClicked: page.dialog.ask(page.text("map_delete_question").replace("{map}", modelData), [
                                { text: page.text("common_back") },
                                { text: page.text("map_delete"), danger: true, run: function() { robotVm.deleteMap(modelData) } }
                            ])
                        }
                    }
                }
            }
            Text {
                visible: robotVm.result.length > 0
                Layout.fillWidth: true
                text: robotVm.result
                color: robotVm.resultOk ? theme.scheduleSuccess : theme.danger
                font.family: "Open Sans"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }

    Card {
        width: parent.width
        height: moreRows.implicitHeight + 28
        ColumnLayout {
            id: moreRows
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            spacing: 8
            Text { text: page.text("camera_address"); color: theme.primary; font.family: "Open Sans"; font.pixelSize: 14; font.weight: Font.DemiBold }
            StyledTextField {
                Layout.fillWidth: true
                text: cameraVm.address
                onEditingFinished: cameraVm.address = text
            }
            Text { Layout.fillWidth: true; text: page.text("trip_log") + ": " + robotVm.logFolder; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; wrapMode: Text.WrapAnywhere }
        }
    }
}
