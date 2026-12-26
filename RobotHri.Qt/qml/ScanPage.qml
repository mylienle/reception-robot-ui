import QtQuick 2.9
import QtQuick.Layouts 1.3

// Scan a new map: the robot is driven with its gamepad while the map grows here.
Rectangle {
    id: page
    Theme { id: theme }
    color: theme.pageBackground
    property var dialog
    signal closed()

    function text(key) {
        app.languageRevision
        return app.t(key)
    }

    function stop() {
        robotVm.stop()
        closed()
    }

    function leave() {
        if (!robotVm.scanning) {
            closed()
            return
        }
        dialog.ask(text(robotVm.scanSaved ? "scan_leave_saved_question" : "scan_leave_question"), [
            { text: text("common_back") },
            { text: text("scan_keep"), run: function() { page.closed() } },
            { text: text("scan_stop"), danger: true, run: function() { page.stop() } }
        ])
    }

    function save() {
        dialog.askText(text("scan_name_question"), "", [
            { text: text("common_back") },
            { text: text("scan_save"), run: function() {
                var problem = robotVm.saveScan(page.dialog.input)
                if (problem.length === 0)
                    return true
                page.dialog.error = page.text(problem)
                return false
            } }
        ])
    }

    // Keeps touches away from the page below.
    MouseArea { anchors.fill: parent; onWheel: {} }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            SmallButton { text: page.text("common_back"); onClicked: page.leave() }
            Text { text: page.text("scan_new"); color: theme.primary; font.family: "Open Sans"; font.pixelSize: 20; font.weight: Font.DemiBold }
            RobotStateBadge { Layout.fillWidth: true; Layout.leftMargin: 8 }
            SmallButton {
                visible: !robotVm.scanning
                text: page.text("scan_start")
                active: true
                enabled: robotVm.canStart
                onClicked: robotVm.startScan()
            }
            SmallButton {
                visible: robotVm.scanning
                text: page.text("scan_save")
                active: true
                enabled: robotVm.canSaveScan && robotVm.scanWidth > 0
                onClicked: page.save()
            }
            SmallButton {
                visible: robotVm.scanning
                text: page.text("scan_stop")
                tint: theme.dangerAccent
                enabled: robotVm.canStop
                onClicked: {
                    if (robotVm.scanSaved)
                        robotVm.stop()
                    else
                        page.dialog.ask(page.text("scan_stop_question"), [
                            { text: page.text("common_back") },
                            { text: page.text("scan_stop"), danger: true, run: function() { robotVm.stop() } }
                        ])
                }
            }
        }
        Text {
            Layout.fillWidth: true
            text: robotVm.result.length > 0 ? robotVm.result : page.text("scan_hint")
            color: robotVm.result.length === 0 ? theme.textMuted : robotVm.resultOk ? theme.scheduleSuccess : theme.danger
            font.family: "Open Sans"
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            RobotMapView {
                anchors.fill: parent
                anchors.margins: 1
                visible: robotVm.scanWidth > 0
                source: "image://robotmap/" + robotVm.scanImageId
                mapWidth: robotVm.scanWidth
                mapHeight: robotVm.scanHeight
                robotVisible: robotVm.scanPoseKnown
                robotX: robotVm.scanRobotX
                robotY: robotVm.scanRobotY
                robotHeading: robotVm.scanRobotHeading
            }
            Text {
                visible: robotVm.scanWidth === 0
                anchors.centerIn: parent
                text: page.text(robotVm.scanning ? "scan_waiting" : "scan_not_started")
                color: theme.textMuted
                font.family: "Open Sans"
                font.pixelSize: 15
            }
        }
    }
}
