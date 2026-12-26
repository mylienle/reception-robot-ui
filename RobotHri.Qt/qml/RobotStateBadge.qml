import QtQuick 2.9

// What the programs on the robot are doing.
Item {
    id: control
    Theme { id: theme }
    readonly property string robotState: robotVm.state

    implicitWidth: row.implicitWidth
    implicitHeight: 20

    function describe() {
        app.languageRevision
        if (robotState === "running" && robotVm.mode === "mapping")
            return app.t("robot_state_scanning")
        var text = app.t("robot_state_" + robotState)
        return robotState === "running" && robotVm.runningMap.length > 0 ? text + " · " + robotVm.runningMap : text
    }

    Row {
        id: row
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: control.robotState === "running" ? theme.scheduleSuccess
                : control.robotState === "error" ? theme.dangerAccent
                : control.robotState === "idle" || control.robotState === "offline" ? theme.switchOff : theme.scheduleWarning
        }
        Text {
            text: control.describe()
            color: theme.textBody
            font.family: "Open Sans"
            font.pixelSize: 13
        }
    }
}
