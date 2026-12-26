import QtQuick 2.9

// A map with stops, planned path, travelled path and the robot with its heading.
// Wheel or pinch zooms, dragging moves the map. Points and names keep their size at every zoom.
Item {
    id: view
    clip: true

    Theme { id: theme }

    property string source: "image://robotmap/" + app.mapImageId
    property int mapWidth: app.mapPixelWidth
    property int mapHeight: app.mapPixelHeight
    property var points: [] // { name, x, y, isGoal, heading }
    property var links: []  // pairs of positions
    property var plannedPath: []
    property var travelledPath: []
    property bool robotVisible: app.robotLocated
    property real robotX: app.robotMapX
    property real robotY: app.robotMapY
    property real robotHeading: app.robotHeading
    property string highlighted: ""
    property bool showAllNames: false
    // Dragging from a stop turns its arrow instead of moving the map.
    property bool aiming: false
    property string aimedStop: ""
    property real aimedHeading: 0

    readonly property color plannedColor: "#8dbdf0"
    readonly property color travelledColor: theme.primary
    readonly property color goalColor: theme.accent
    readonly property color waypointColor: "#a9b8c9"
    readonly property color highlightColor: theme.scheduleWarning

    // Map pixels; radius is the reach of a finger.
    signal tapped(real x, real y, real radius)
    signal aimed(string stop, real x, real y)

    function stopAt(x, y, radius) {
        var nearest = ""
        for (var i = 0; i < points.length; ++i) {
            var distance = Math.sqrt(Math.pow(points[i].x - x, 2) + Math.pow(points[i].y - y, 2))
            if (points[i].isGoal && distance <= radius) {
                nearest = points[i].name
                radius = distance
            }
        }
        return nearest
    }

    function turnArrow(x, y) {
        for (var i = 0; i < points.length; ++i) {
            if (points[i].name === aimedStop)
                aimedHeading = Math.atan2(points[i].y - y, x - points[i].x) * 180 / Math.PI
        }
    }

    readonly property real fitZoom: mapWidth > 0 && mapHeight > 0 && width > 0 && height > 0
        ? Math.min(width / mapWidth, height / mapHeight) : 1
    readonly property real zoomStep: 1.25
    readonly property real maximumZoom: 8
    // Below this the names of the points between the stops would cover each other.
    readonly property bool showWaypointNames: showAllNames || zoom >= 2.5

    property bool fitted: true
    property real zoom: 1 // screen pixels per map pixel
    property real offsetX: 0
    property real offsetY: 0

    function fit() {
        fitted = true
        zoom = fitZoom
        offsetX = (width - mapWidth * zoom) / 2
        offsetY = (height - mapHeight * zoom) / 2
    }

    // Keeps the middle of the view on the map, so the map cannot get lost.
    function moveTo(x, y) {
        offsetX = Math.max(width / 2 - mapWidth * zoom, Math.min(width / 2, x))
        offsetY = Math.max(height / 2 - mapHeight * zoom, Math.min(height / 2, y))
    }

    function zoomAt(newZoom, x, y) {
        newZoom = Math.max(fitZoom, Math.min(maximumZoom, newZoom))
        if (newZoom <= fitZoom) {
            fit()
            return
        }
        var mapX = (x - offsetX) / zoom
        var mapY = (y - offsetY) / zoom
        fitted = false
        zoom = newZoom
        moveTo(x - mapX * zoom, y - mapY * zoom)
    }

    // Length of the part of a line that is inside a box.
    function lengthInside(x1, y1, x2, y2, box) {
        var from = 0
        var to = 1
        var starts = [x1, y1]
        var steps = [x2 - x1, y2 - y1]
        var lows = [box.x, box.y]
        var highs = [box.x + box.width, box.y + box.height]
        for (var i = 0; i < 2; ++i) {
            if (Math.abs(steps[i]) < 0.001) {
                if (starts[i] < lows[i] || starts[i] > highs[i])
                    return 0
                continue
            }
            var a = (lows[i] - starts[i]) / steps[i]
            var b = (highs[i] - starts[i]) / steps[i]
            from = Math.max(from, Math.min(a, b))
            to = Math.min(to, Math.max(a, b))
        }
        return to > from ? (to - from) * Math.sqrt(steps[0] * steps[0] + steps[1] * steps[1]) : 0
    }

    function pathInside(path, box) {
        var total = 0
        for (var i = 1; i < path.length; ++i)
            total += lengthInside(path[i - 1].x * zoom, path[i - 1].y * zoom, path[i].x * zoom, path[i].y * zoom, box)
        return total
    }

    // Puts every name on the side of its point where it covers the least: first the path of the
    // robot, then other names and points. Returns the top left corner from the point, or null.
    function placeNames() {
        var result = []
        var placed = []
        var order = []
        var i
        for (i = 0; i < points.length; ++i) {
            result.push(null)
            if (points[i].isGoal)
                order.push(i)
        }
        for (i = 0; i < points.length; ++i) {
            if (!points[i].isGoal && (showWaypointNames || points[i].name === highlighted))
                order.push(i)
        }
        for (var n = 0; n < order.length; ++n) {
            var point = points[order[n]]
            var px = point.x * zoom
            var py = point.y * zoom
            var metrics = point.isGoal ? goalMetrics : waypointMetrics
            var w = Math.ceil(metrics.advanceWidth(point.name)) + 8
            var h = Math.ceil(metrics.height) + 2
            var gap = point.isGoal ? 10 : 6
            var side = gap * 0.7
            var spots = [
                [gap, -h / 2], [-gap - w, -h / 2], [-w / 2, -gap - h], [-w / 2, gap],
                [side, -side - h], [side, side], [-side - w, -side - h], [-side - w, side]
            ]
            var best = null
            var bestCost = 0
            for (var k = 0; k < spots.length; ++k) {
                var box = { x: px + spots[k][0], y: py + spots[k][1], width: w, height: h }
                var cost = k + 20 * pathInside(plannedPath, box)
                for (i = 0; i < links.length; ++i)
                    cost += pathInside(links[i], box)
                if (point.heading !== undefined) {
                    var angle = point.heading * Math.PI / 180
                    cost += 20 * lengthInside(px, py, px + 38 * Math.cos(angle), py - 38 * Math.sin(angle), box)
                }
                for (i = 0; i < points.length; ++i) {
                    var reach = points[i].isGoal ? 8 : 4
                    if (i !== order[n] && points[i].x * zoom > box.x - reach && points[i].x * zoom < box.x + w + reach
                            && points[i].y * zoom > box.y - reach && points[i].y * zoom < box.y + h + reach)
                        cost += points[i].isGoal ? 300 : 40
                }
                for (i = 0; i < placed.length; ++i) {
                    if (box.x < placed[i].x + placed[i].width && placed[i].x < box.x + w
                            && box.y < placed[i].y + placed[i].height && placed[i].y < box.y + h)
                        cost += 400
                }
                if (fitted && (box.x + offsetX < 0 || box.x + w + offsetX > width
                        || box.y + offsetY < 0 || box.y + h + offsetY > height))
                    cost += 400
                if (best === null || cost < bestCost) {
                    best = box
                    bestCost = cost
                }
            }
            placed.push(best)
            result[order[n]] = { x: best.x - px, y: best.y - py, width: w, height: h }
        }
        return result
    }

    readonly property var namePlaces: placeNames()

    FontMetrics { id: goalMetrics; font.family: "Open Sans"; font.pixelSize: 12; font.weight: Font.DemiBold }
    FontMetrics { id: waypointMetrics; font.family: "Open Sans"; font.pixelSize: 10 }

    function keepInPlace() {
        if (fitted || zoom < fitZoom)
            fit()
        else
            moveTo(offsetX, offsetY)
    }

    onWidthChanged: keepInPlace()
    onHeightChanged: keepInPlace()
    onMapWidthChanged: keepInPlace()
    onMapHeightChanged: keepInPlace()
    onLinksChanged: paths.requestPaint()
    onPlannedPathChanged: paths.requestPaint()
    onTravelledPathChanged: paths.requestPaint()
    onZoomChanged: paths.requestPaint()
    onOffsetXChanged: paths.requestPaint()
    onOffsetYChanged: paths.requestPaint()
    Component.onCompleted: fit()

    // The colour of unknown space in the map images.
    Rectangle { anchors.fill: parent; color: "#e9eff7" }

    Image {
        x: view.offsetX
        y: view.offsetY
        width: view.mapWidth * view.zoom
        height: view.mapHeight * view.zoom
        source: view.source
        mipmap: true
    }

    Canvas {
        id: paths
        anchors.fill: parent

        function drawPath(ctx, points, color, lineWidth) {
            if (points.length < 2)
                return
            ctx.strokeStyle = color
            ctx.lineWidth = lineWidth
            ctx.lineJoin = "round"
            ctx.lineCap = "round"
            ctx.beginPath()
            ctx.moveTo(view.offsetX + points[0].x * view.zoom, view.offsetY + points[0].y * view.zoom)
            for (var i = 1; i < points.length; ++i)
                ctx.lineTo(view.offsetX + points[i].x * view.zoom, view.offsetY + points[i].y * view.zoom)
            ctx.stroke()
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            for (var i = 0; i < view.links.length; ++i)
                drawPath(ctx, view.links[i], "#c3d3e6", 2)
            drawPath(ctx, view.plannedPath, view.plannedColor, 7)
            drawPath(ctx, view.travelledPath, view.travelledColor, 2)
        }
    }

    Repeater {
        model: view.points
        Item {
            readonly property bool chosen: modelData.name === view.highlighted
            x: view.offsetX + modelData.x * view.zoom
            y: view.offsetY + modelData.y * view.zoom
            z: chosen ? 3 : modelData.isGoal ? 2 : 1
            // The direction the robot faces at this stop.
            Canvas {
                readonly property bool turning: modelData.isGoal && modelData.name === view.aimedStop
                visible: turning || modelData.heading !== undefined
                y: -8
                width: 38
                height: 16
                transformOrigin: Item.Left
                rotation: turning ? -view.aimedHeading : modelData.heading === undefined ? 0 : -modelData.heading
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    ctx.fillStyle = view.highlightColor
                    ctx.fillRect(4, 6.5, 24, 3)
                    ctx.beginPath()
                    ctx.moveTo(37, 8)
                    ctx.lineTo(25, 1.5)
                    ctx.lineTo(25, 14.5)
                    ctx.closePath()
                    ctx.fill()
                }
            }
            Rectangle {
                visible: chosen
                anchors.centerIn: parent
                width: 28
                height: 28
                radius: 14
                color: view.highlightColor
                opacity: 0.25
            }
            Rectangle {
                anchors.centerIn: parent
                width: modelData.isGoal ? 12 : 6
                height: width
                radius: width / 2
                color: chosen ? view.highlightColor : modelData.isGoal ? view.goalColor : view.waypointColor
                border.color: "#ffffff"
                border.width: modelData.isGoal ? 2 : 1
            }
            Text {
                readonly property var place: index < view.namePlaces.length ? view.namePlaces[index] : null
                // The robot is bigger than the point it stands on, so the name moves away from it.
                readonly property int away: view.robotVisible && Math.abs(view.robotX - modelData.x) * view.zoom < 16
                    && Math.abs(view.robotY - modelData.y) * view.zoom < 16 ? 10 : 0
                visible: place !== null
                x: place === null ? 0 : place.x + (place.x >= 0 ? away : place.x <= -place.width ? -away : 0)
                y: place === null ? 0 : place.y + (place.y >= 0 ? away : place.y <= -place.height ? -away : 0)
                width: place === null ? 0 : place.width
                height: place === null ? 0 : place.height
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: modelData.name
                color: modelData.isGoal ? theme.textPrimary : theme.textMuted
                // A thin white edge keeps the name readable on walls.
                style: Text.Outline
                styleColor: "#ffffff"
                font.family: "Open Sans"
                font.pixelSize: modelData.isGoal ? 12 : 10
                font.weight: modelData.isGoal ? Font.DemiBold : Font.Normal
            }
        }
    }

    Item {
        visible: view.robotVisible
        x: view.offsetX + view.robotX * view.zoom
        y: view.offsetY + view.robotY * view.zoom
        z: 4
        Rectangle { anchors.centerIn: parent; width: 36; height: 36; radius: 18; color: theme.accent; opacity: 0.18 }
        Rectangle { anchors.centerIn: parent; width: 24; height: 24; radius: 12; color: theme.primary; border.color: "#ffffff"; border.width: 2 }
        // Points to the heading of the robot, which turns counterclockwise; rotation turns clockwise.
        Canvas {
            anchors.centerIn: parent
            width: 14
            height: 14
            rotation: -view.robotHeading
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                ctx.fillStyle = "#ffffff"
                ctx.beginPath()
                ctx.moveTo(13, 7)
                ctx.lineTo(2, 1.5)
                ctx.lineTo(5, 7)
                ctx.lineTo(2, 12.5)
                ctx.closePath()
                ctx.fill()
            }
        }
    }

    PinchArea {
        anchors.fill: parent
        property real startZoom: 1
        onPinchStarted: startZoom = view.zoom
        onPinchUpdated: {
            view.zoomAt(startZoom * pinch.scale, pinch.center.x, pinch.center.y)
            if (!view.fitted)
                view.moveTo(view.offsetX + pinch.center.x - pinch.previousCenter.x,
                            view.offsetY + pinch.center.y - pinch.previousCenter.y)
        }

        MouseArea {
            anchors.fill: parent
            property real lastX: 0
            property real lastY: 0
            property real startX: 0
            property real startY: 0
            property bool dragging: false
            property string pressedStop: ""
            function mapX(mouse) { return (mouse.x - view.offsetX) / view.zoom }
            function mapY(mouse) { return (mouse.y - view.offsetY) / view.zoom }
            onPressed: {
                startX = mouse.x
                startY = mouse.y
                dragging = false
                lastX = mouse.x
                lastY = mouse.y
                pressedStop = view.aiming ? view.stopAt(mapX(mouse), mapY(mouse), 24 / view.zoom) : ""
            }
            onCanceled: view.aimedStop = ""
            onPositionChanged: {
                // A finger is never quite still.
                if (!dragging && Math.abs(mouse.x - startX) + Math.abs(mouse.y - startY) <= 8)
                    return
                dragging = true
                if (pressedStop.length > 0) {
                    view.aimedStop = pressedStop
                    view.turnArrow(mapX(mouse), mapY(mouse))
                    return
                }
                view.fitted = false
                view.moveTo(view.offsetX + mouse.x - lastX, view.offsetY + mouse.y - lastY)
                lastX = mouse.x
                lastY = mouse.y
            }
            onReleased: {
                if (view.aimedStop.length > 0) {
                    view.aimed(view.aimedStop, mapX(mouse), mapY(mouse))
                    view.aimedStop = ""
                } else if (!dragging) {
                    view.tapped(mapX(mouse), mapY(mouse), 16 / view.zoom)
                }
            }
            onWheel: view.zoomAt(view.zoom * Math.pow(view.zoomStep, wheel.angleDelta.y / 120), wheel.x, wheel.y)
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        width: 40
        height: 120
        radius: 8
        color: theme.surface
        border.color: theme.borderSelected
        z: 5
        Repeater {
            model: ["+", "\u2212", ""]
            Item {
                y: index * 40
                width: 40
                height: 40
                Rectangle { anchors.fill: parent; anchors.margins: 2; radius: 6; visible: button.pressed; color: theme.surfaceHover }
                Rectangle { visible: index > 0; x: 8; width: 24; height: 1; color: theme.border }
                Text {
                    visible: index < 2
                    anchors.centerIn: parent
                    text: modelData
                    color: theme.textPrimary
                    font.pixelSize: 20
                }
                // Corners of a frame: show the whole map.
                Repeater {
                    model: index === 2 ? 4 : 0
                    Item {
                        x: index % 2 === 0 ? 13 : 27
                        y: index < 2 ? 13 : 27
                        rotation: [0, 90, 270, 180][index]
                        Rectangle { width: 5; height: 1.5; color: theme.textPrimary }
                        Rectangle { width: 1.5; height: 5; color: theme.textPrimary }
                    }
                }
                MouseArea {
                    id: button
                    anchors.fill: parent
                    onClicked: {
                        if (index === 2)
                            view.fit()
                        else
                            view.zoomAt(view.zoom * (index === 0 ? view.zoomStep : 1 / view.zoomStep), view.width / 2, view.height / 2)
                    }
                }
            }
        }
    }
}
