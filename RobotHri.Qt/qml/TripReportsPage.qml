import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

// Reports of earlier trips: choose a map and a day, then a trip to see its report, its
// drive on the map and its charts.
Item {
    id: page
    Theme { id: theme }

    readonly property var reports: navigationVm.tripReports
    property string map: ""     // empty: all
    property string day: ""     // dd/MM/yyyy, empty: all
    readonly property var maps: values(function(report) { return report.map })
    readonly property var days: values(dayOf)
    readonly property var shown: reports.filter(function(report) {
        return (map === "" || report.map === map) && (day === "" || dayOf(report) === day)
    })
    readonly property var totals: summary(shown)
    property var report: null
    readonly property var samples: report === null ? ({}) : navigationVm.tripSamples(report)
    readonly property bool hasCharts: samples.errors !== undefined
    readonly property var journey: report === null ? ({}) : navigationVm.tripJourney(report)
    readonly property bool hasJourney: journey.source !== undefined
    property bool chartsShown: false

    onJourneyChanged: journeyMap.fit()

    // Keeps the chosen trip while it is in the list.
    onShownChanged: {
        var chosen = report === null ? "" : idOf(report)
        if (!shown.some(function(other) { return idOf(other) === chosen }))
            report = shown.length > 0 ? shown[0] : null
    }

    function text(key) {
        app.languageRevision
        return app.t(key)
    }

    function showLatest() {
        map = ""
        day = ""
        report = reports.length > 0 ? reports[0] : null
        list.positionViewAtBeginning()
    }

    function dayOf(report) { return report.startedAt.slice(0, 10) }
    function idOf(report) { return report.startedAt + (report.startTime || "") + report.map + report.place }

    function values(of) {
        return reports.map(of).filter(function(value, index, all) { return all.indexOf(value) === index })
    }

    function summary(reports) {
        var ratings = [0, 0, 0]
        var error = 0
        var measured = 0
        var disconnected = [0, 0]
        var silent = [0, 0]
        reports.forEach(function(report) {
            if (report.rating >= 0)
                ++ratings[report.rating]
            report.checks.forEach(function(check) {
                if (check.key === "trip_average_error") {
                    error += parseFloat(check.value)
                    ++measured
                }
            })
            var lost = details.outages(report, true)
            var quiet = details.outages(report, false)
            disconnected = [disconnected[0] + lost[0], disconnected[1] + lost[1]]
            silent = [silent[0] + quiet[0], silent[1] + quiet[1]]
        })
        return { ratings: ratings, error: measured > 0 ? (error / measured).toFixed(2) + " m" : "\u2014", disconnected: disconnected, silent: silent }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.topMargin: 8
        anchors.rightMargin: 12
        anchors.bottomMargin: 10
        spacing: 10

        HeaderBar { title: page.text("trip_report"); Layout.fillWidth: true }

        GridLayout {
            readonly property bool narrow: page.width < 1000
            Layout.fillWidth: true
            columns: narrow ? 2 : 3
            columnSpacing: 10
            rowSpacing: 8
            StyledComboBox {
                Layout.fillWidth: parent.narrow
                Layout.preferredWidth: 190
                Layout.preferredHeight: 44
                model: [page.text("trip_all_maps")].concat(page.maps)
                displayText: page.map === "" ? page.text("trip_all_maps") : page.map
                popup.onAboutToShow: currentIndex = page.maps.indexOf(page.map) + 1
                onActivated: page.map = index === 0 ? "" : page.maps[index - 1]
            }
            StyledComboBox {
                Layout.fillWidth: parent.narrow
                Layout.preferredWidth: 190
                Layout.preferredHeight: 44
                model: [page.text("trip_all_days")].concat(page.days)
                displayText: page.day === "" ? page.text("trip_all_days") : page.day
                popup.onAboutToShow: currentIndex = page.days.indexOf(page.day) + 1
                onActivated: page.day = index === 0 ? "" : page.days[index - 1]
            }
            Card {
                Layout.columnSpan: parent.narrow ? 2 : 1
                Layout.fillWidth: true
                Layout.preferredHeight: 54
                RowLayout {
                    anchors.fill: parent
                    spacing: 0
                    Repeater {
                        model: [
                            ["trip_count", page.shown.length],
                            ["trip_ratings", page.totals.ratings.join(" / ")],
                            ["trip_mean_error", page.totals.error],
                            ["trip_disconnected", details.outageText(page.totals.disconnected)],
                            ["trip_silent", details.outageText(page.totals.silent)]
                        ]
                        InfoCard { Layout.fillWidth: true; Layout.preferredWidth: index === 0 ? 2 : 3; title: page.text(modelData[0]); value: modelData[1] }
                    }
                }
            }
        }

        Text {
            visible: page.shown.length === 0
            text: page.text(page.reports.length === 0 ? "trip_none" : "trip_none_match")
            color: theme.textMuted
            font.family: "Open Sans"
            font.pixelSize: 14
        }
        Item { visible: page.shown.length === 0; Layout.fillHeight: true }

        RowLayout {
            visible: page.shown.length > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            ListView {
                id: list
                Layout.preferredWidth: 270
                Layout.fillHeight: true
                clip: true
                spacing: 6
                model: page.shown
                ScrollBar.vertical: ScrollBar { }
                delegate: Rectangle {
                    readonly property bool chosen: page.report !== null && page.idOf(modelData) === page.idOf(page.report)
                    width: ListView.view.width
                    height: 54
                    radius: 10
                    color: chosen ? theme.surfaceHover : theme.surface
                    border.color: chosen ? theme.accent : theme.border
                    MouseArea { anchors.fill: parent; onClicked: page.report = modelData }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10
                        Rectangle { Layout.preferredWidth: 10; Layout.preferredHeight: 10; radius: 5; color: details.ratingColor(modelData) }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Text { Layout.fillWidth: true; text: modelData.place; color: theme.textPrimary; font.family: "Open Sans"; font.pixelSize: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            Text { Layout.fillWidth: true; text: modelData.startedAt + "  \u00B7  " + modelData.map; color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 11; elide: Text.ElideRight }
                        }
                        Text { text: details.ratingName(modelData); color: theme.textBody; font.family: "Open Sans"; font.pixelSize: 12 }
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Row {
                    id: views
                    x: 14
                    y: 12
                    spacing: 6
                    SmallButton { height: 32; text: page.text("trip_journey"); active: !page.chartsShown; onClicked: page.chartsShown = false }
                    SmallButton { height: 32; text: page.text("trip_charts"); active: page.chartsShown; onClicked: page.chartsShown = true }
                }
                RobotMapView {
                    id: journeyMap
                    visible: !page.chartsShown && page.hasJourney
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: views.bottom
                    anchors.bottom: journeyLegend.top
                    anchors.leftMargin: 1
                    anchors.rightMargin: 1
                    anchors.topMargin: 12
                    anchors.bottomMargin: 8
                    source: page.hasJourney ? "image://robotmap/" + page.journey.source : ""
                    mapWidth: page.journey.width || 0
                    mapHeight: page.journey.height || 0
                    points: page.journey.points || []
                    plannedPath: page.journey.plannedPath || []
                    travelledPath: page.journey.travelledPath || []
                    highlighted: page.report ? page.report.place : ""
                    robotVisible: false
                }
                MapLegend {
                    id: journeyLegend
                    visible: journeyMap.visible
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 16
                    anchors.bottomMargin: 8
                    view: journeyMap
                }
                Text {
                    visible: !(page.chartsShown ? page.hasCharts : page.hasJourney)
                    anchors.centerIn: parent
                    width: parent.width - 40
                    text: page.text(page.chartsShown ? "trip_chart_none" : "trip_journey_none")
                    color: theme.textMuted
                    font.family: "Open Sans"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                ColumnLayout {
                    visible: page.chartsShown && page.hasCharts
                    anchors.fill: parent
                    anchors.margins: 14
                    anchors.topMargin: 54
                    spacing: 10
                    TripChart {
                        id: errorChart
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        title: page.text("trip_chart_error")
                        unit: "m"
                        points: page.samples.errors || []
                        outages: page.report ? page.report.outages || [] : []
                        seconds: page.report ? page.report.seconds + 1 : 1 // the report rounds it
                        limit: page.samples.limit || 0
                        limitName: page.text("trip_chart_limit")
                        highestName: page.text("trip_chart_highest")
                    }
                    TripChart {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        title: page.text("trip_chart_speed")
                        unit: "m/s"
                        points: page.samples.speeds || []
                        outages: errorChart.outages
                        seconds: errorChart.seconds
                        highestName: errorChart.highestName
                    }
                    Row {
                        visible: errorChart.outages.length > 0
                        spacing: 18
                        Repeater {
                            model: [
                                { key: "trip_disconnected", color: errorChart.disconnectedColor },
                                { key: "trip_silent", color: errorChart.silentColor }
                            ]
                            Row {
                                spacing: 7
                                Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 16; height: 12; color: modelData.color }
                                Text { text: page.text(modelData.key); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 11 }
                            }
                        }
                    }
                }
            }

            Flickable {
                Layout.preferredWidth: 270
                Layout.fillHeight: true
                clip: true
                contentHeight: side.height
                boundsBehavior: Flickable.StopAtBounds
                Column {
                    id: side
                    width: parent.width
                    spacing: 10
                    TripReportCard {
                        id: details
                        width: parent.width
                        height: implicitHeight
                        report: page.report || ({})
                    }
                    Text { width: parent.width; text: page.text("trip_rating_help"); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 11; wrapMode: Text.WordWrap }
                }
            }
        }
    }
}
