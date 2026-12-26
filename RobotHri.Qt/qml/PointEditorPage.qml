import QtQuick 2.9
import QtQuick.Layouts 1.3

// Edit the stops and path points of a map.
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

    function hint() {
        var name = map.aimedStop || pointEditor.selected
        if (name.length === 0)
            return text("points_hint_" + pointEditor.tool)
        if (pointEditor.tool === "heading") {
            var heading = map.aimedHeading
            if (map.aimedStop.length === 0) {
                heading = undefined
                for (var i = 0; i < pointEditor.points.length; ++i) {
                    if (pointEditor.points[i].name === name)
                        heading = pointEditor.points[i].heading
                }
            }
            if (heading !== undefined)
                return text("points_hint_heading_set").replace("{name}", name).replace("{angle}", (Math.round(heading) + 360) % 360)
        }
        return text("points_hint_" + pointEditor.tool + "_2").replace("{name}", name)
    }

    function leave() {
        if (!pointEditor.changed) {
            closed()
            return
        }
        dialog.ask(text("points_discard_question"), [
            { text: text("common_back") },
            { text: text("points_discard"), danger: true, run: function() { page.closed() } }
        ])
    }

    function write() {
        if (pointEditor.save()) {
            closed()
            return true
        }
        dialog.ask(text("points_save_failed"), [{ text: text("common_back") }])
        return false
    }

    function save() {
        var warnings = pointEditor.warnings()
        if (warnings.length === 0) {
            write()
            return
        }
        dialog.ask(warnings.join("\n\n"), [
            { text: text("common_back") },
            { text: text("points_save_anyway"), run: function() { return page.write() } }
        ])
    }

    Connections {
        target: pointEditor
        onOpened: map.fit()
        onStopNameNeeded: page.dialog.askText(page.text("points_name_question"), pointEditor.suggestedStopName(), [
            { text: page.text("common_back") },
            { text: page.text("points_add"), run: function() {
                var problem = pointEditor.addStop(page.dialog.input)
                if (problem.length === 0)
                    return true
                page.dialog.error = page.text(problem)
                return false
            } }
        ])
    }

    MouseArea { anchors.fill: parent; onWheel: {} }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            SmallButton { text: page.text("common_back"); onClicked: page.leave() }
            Text { Layout.fillWidth: true; text: page.text("points_edit") + " · " + pointEditor.mapName; color: theme.primary; font.family: "Open Sans"; font.pixelSize: 20; font.weight: Font.DemiBold; elide: Text.ElideRight }
            SmallButton { text: page.text("points_undo"); enabled: pointEditor.canUndo; onClicked: pointEditor.undo() }
            SmallButton { text: page.text("points_save"); active: true; enabled: pointEditor.changed; onClicked: page.save() }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: ["stop", "point", "connect", "heading", "move", "delete"]
                SmallButton {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: page.text("points_tool_" + modelData)
                    active: pointEditor.tool === modelData
                    tint: modelData === "delete" ? theme.dangerAccent : theme.accent
                    onClicked: pointEditor.tool = modelData
                }
            }
        }
        Text {
            Layout.fillWidth: true
            text: page.hint()
            color: theme.textMuted
            font.family: "Open Sans"
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            RobotMapView {
                id: map
                anchors.fill: parent
                anchors.margins: 1
                source: "image://robotmap/" + pointEditor.imageId
                mapWidth: pointEditor.mapWidth
                mapHeight: pointEditor.mapHeight
                points: pointEditor.points
                links: pointEditor.links
                highlighted: pointEditor.selected
                showAllNames: zoom >= 1.4
                robotVisible: app.robotLocated && app.mapName === pointEditor.mapName
                aiming: pointEditor.tool === "heading"
                onTapped: pointEditor.tap(x, y, radius)
                onAimed: pointEditor.aim(stop, x, y)
            }
        }
    }
}
