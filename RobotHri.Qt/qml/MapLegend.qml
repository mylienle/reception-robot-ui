import QtQuick 2.9

// Explains the colours of a RobotMapView.
Flow {
    id: legend
    Theme { id: theme }

    property Item view: null
    property bool showPoints: true

    spacing: 6

    Repeater {
        model: [
            { key: "nav_legend_goal", color: legend.view.goalColor, width: 10, height: 10 },
            { key: "nav_legend_waypoint", color: legend.view.waypointColor, width: 6, height: 6 },
            { key: "nav_legend_planned", color: legend.view.plannedColor, width: 22, height: 6 },
            { key: "nav_legend_travelled", color: legend.view.travelledColor, width: 22, height: 2 }
        ]
        Item {
            visible: index > 1 || legend.showPoints
            width: sign.width + name.implicitWidth + 23
            height: 16
            Rectangle { id: sign; anchors.verticalCenter: parent.verticalCenter; width: modelData.width; height: modelData.height; radius: height / 2; color: modelData.color }
            Text {
                id: name
                anchors.left: sign.right
                anchors.leftMargin: 7
                anchors.verticalCenter: parent.verticalCenter
                text: { app.languageRevision; return app.t(modelData.key) }
                color: theme.textMuted
                font.family: "Open Sans"
                font.pixelSize: 11
            }
        }
    }
}
