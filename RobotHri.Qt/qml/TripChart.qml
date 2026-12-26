import QtQuick 2.9
import QtQuick.Layouts 1.3

// One value of a trip over time. Shows the value under the finger or mouse.
ColumnLayout {
    id: chart
    Theme { id: theme }
    spacing: 4

    property string title: ""
    property string unit: ""
    property var points: []     // x: seconds since the start, y: value
    property var outages: []    // see TripLog
    property real seconds: 1    // length of the trip
    property real limit: 0      // 0: none
    property string limitName: ""
    property string highestName: ""

    readonly property color disconnectedColor: "#33e53935"
    readonly property color silentColor: "#40f0a800"

    readonly property int leftSpace: 38
    readonly property int bottomSpace: 20
    readonly property real highest: points.reduce(function(top, point) { return Math.max(top, point.y) }, 0)
    readonly property real stepY: niceStep(Math.max(highest, limit, 0.1) * 1.1 / 4)
    readonly property real maximumY: Math.ceil(Math.max(highest, limit, 0.1) * 1.05 / stepY) * stepY
    // The nearest point under the finger or mouse, or null.
    property var touched: null

    onPointsChanged: { touched = null; canvas.requestPaint() }
    onOutagesChanged: canvas.requestPaint()
    onLimitNameChanged: canvas.requestPaint()

    function niceStep(value) {
        var size = Math.pow(10, Math.floor(Math.log(value) / Math.LN10))
        var steps = [1, 2, 5, 10]
        for (var i = 0; i < steps.length; ++i) {
            if (steps[i] * size >= value)
                return steps[i] * size
        }
    }

    function timeStep() {
        var steps = [1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 1200, 1800, 3600]
        for (var i = 0; i < steps.length; ++i) {
            if (seconds / steps[i] <= Math.max(2, plot.width / 70))
                return steps[i]
        }
        return Math.ceil(seconds / 36000) * 3600
    }

    function clock(time) {
        var rest = Math.floor(time % 60)
        return Math.floor(time / 60) + ":" + (rest < 10 ? "0" : "") + rest
    }

    function plotX(time) { return leftSpace + time / Math.max(1, seconds) * (plot.width - leftSpace - 6) }
    function plotY(value) { return 6 + (1 - value / maximumY) * (plot.height - bottomSpace - 6) }

    function interrupted(from, to) {
        return outages.some(function(outage) { return outage.from < to && outage.to > from })
    }

    RowLayout {
        Layout.fillWidth: true
        Text { Layout.fillWidth: true; text: chart.title; color: theme.textPrimary; font.family: "Open Sans"; font.pixelSize: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Text {
            text: chart.touched !== null ? chart.clock(chart.touched.x) + "  \u00B7  " + chart.touched.y.toFixed(2) + " " + chart.unit
                : chart.points.length > 0 ? chart.highestName + ": " + chart.highest.toFixed(2) + " " + chart.unit : ""
            color: theme.textBody
            font.family: "Open Sans"
            font.pixelSize: 12
        }
    }

    Item {
        id: plot
        Layout.fillWidth: true
        Layout.fillHeight: true

        Canvas {
            id: canvas
            anchors.fill: parent
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                var bottomY = chart.plotY(0)
                var i

                for (i = 0; i < chart.outages.length; ++i) {
                    var outage = chart.outages[i]
                    var from = chart.plotX(outage.from)
                    ctx.fillStyle = outage.disconnected ? chart.disconnectedColor : chart.silentColor
                    ctx.fillRect(from, 6, Math.max(2, chart.plotX(outage.to) - from), bottomY - 6)
                }

                ctx.font = "11px 'Open Sans'"
                ctx.lineWidth = 1
                ctx.strokeStyle = theme.controlTrack
                ctx.fillStyle = theme.textMuted
                ctx.textAlign = "right"
                ctx.textBaseline = "middle"
                for (i = 0; i * chart.stepY <= chart.maximumY * 1.001; ++i) {
                    var y = Math.round(chart.plotY(i * chart.stepY)) + 0.5
                    ctx.beginPath()
                    ctx.moveTo(chart.leftSpace, y)
                    ctx.lineTo(width - 6, y)
                    ctx.stroke()
                    ctx.fillText((i * chart.stepY).toFixed(chart.stepY < 0.1 ? 2 : 1), chart.leftSpace - 6, y)
                }
                ctx.textBaseline = "alphabetic"
                ctx.textAlign = "center"
                var step = chart.timeStep()
                for (var time = 0; time <= chart.seconds; time += step)
                    ctx.fillText(chart.clock(time), Math.min(chart.plotX(time), width - 16), height - 4)

                if (chart.limit > 0) {
                    // Qt 5.9 has no setLineDash.
                    var limitY = chart.plotY(chart.limit)
                    ctx.strokeStyle = theme.textMuted
                    ctx.lineWidth = 1.5
                    ctx.beginPath()
                    for (var x = chart.leftSpace; x < width - 6; x += 10) {
                        ctx.moveTo(x, limitY)
                        ctx.lineTo(Math.min(x + 6, width - 6), limitY)
                    }
                    ctx.stroke()
                }

                ctx.strokeStyle = theme.accent
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                ctx.lineCap = "round"
                ctx.beginPath()
                for (i = 0; i < chart.points.length; ++i) {
                    var point = chart.points[i]
                    if (i === 0 || chart.interrupted(chart.points[i - 1].x, point.x))
                        ctx.moveTo(chart.plotX(point.x), chart.plotY(point.y))
                    else
                        ctx.lineTo(chart.plotX(point.x), chart.plotY(point.y))
                }
                ctx.stroke()

                if (chart.limit > 0) {
                    var label = chart.limitName + " " + chart.limit.toFixed(2) + " " + chart.unit
                    var labelWidth = ctx.measureText(label).width
                    ctx.fillStyle = "#d9ffffff" // keeps the label readable on the line
                    ctx.fillRect(width - 14 - labelWidth, limitY - 17, labelWidth + 8, 14)
                    ctx.fillStyle = theme.textBody
                    ctx.textAlign = "right"
                    ctx.fillText(label, width - 10, limitY - 6)
                }
            }
        }

        Rectangle {
            visible: chart.touched !== null
            x: chart.touched !== null ? Math.round(chart.plotX(chart.touched.x)) : 0
            y: 6
            width: 1
            height: parent.height - chart.bottomSpace - 6
            color: theme.textMuted
        }
        Rectangle {
            visible: chart.touched !== null
            x: chart.touched !== null ? chart.plotX(chart.touched.x) - 6 : 0
            y: chart.touched !== null ? chart.plotY(chart.touched.y) - 6 : 0
            width: 12
            height: 12
            radius: 6
            color: theme.accent
            border.width: 2
            border.color: theme.surface
        }
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onPressed: touch(mouse.x)
            onPositionChanged: touch(mouse.x)
            onExited: chart.touched = null

            function touch(x) {
                var nearest = null
                for (var i = 0; i < chart.points.length; ++i) {
                    if (nearest === null || Math.abs(chart.plotX(chart.points[i].x) - x) < Math.abs(chart.plotX(nearest.x) - x))
                        nearest = chart.points[i]
                }
                chart.touched = nearest
            }
        }
    }
}
