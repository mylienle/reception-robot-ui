import QtQuick 2.9
import QtQuick.Layouts 1.3

// The report of one trip, with a rating for every measure.
Card {
    id: card
    Theme { id: theme }

    property var report: ({})
    property bool closable: false
    signal closed()
    signal detailsRequested()

    // Ratings of TripLog.cpp.
    readonly property var ratingColors: [theme.scheduleSuccess, theme.scheduleWarning, theme.dangerAccent]
    readonly property var ratingNames: ["trip_rating_good", "trip_rating_fair", "trip_rating_poor"]

    implicitHeight: rows.implicitHeight + 28

    function text(key) {
        app.languageRevision
        return app.t(key)
    }

    function ratingColor(report) {
        return report.rating >= 0 ? ratingColors[report.rating] : theme.textMuted
    }

    function ratingName(report) {
        return text(!report.arrived ? "trip_cancelled" : report.rating >= 0 ? ratingNames[report.rating] : "trip_not_rated")
    }

    // [times, seconds] without a connection, or connected but without a position.
    function outages(report, disconnected) {
        var times = 0
        var seconds = 0
        var list = report.outages || []
        for (var i = 0; i < list.length; ++i) {
            if (list[i].disconnected === disconnected) {
                ++times
                seconds += list[i].to - list[i].from
            }
        }
        return [times, seconds]
    }

    function outageText(outage) {
        return outage[0] === 0 ? text("trip_outage_none")
            : text("trip_outage").replace("{times}", outage[0]).replace("{seconds}", outage[1].toFixed(0))
    }

    // Reports of older versions do not have the outages.
    function outageRows(report) {
        return report.outages === undefined ? [] : [
            { key: "trip_disconnected", value: outageText(outages(report, true)), rating: -1 },
            { key: "trip_silent", value: outageText(outages(report, false)), rating: -1 }
        ]
    }

    function duration(seconds) {
        var rest = seconds % 60
        return Math.floor(seconds / 60) + ":" + (rest < 10 ? "0" : "") + rest
    }

    // Keeps touches away from the map below.
    MouseArea { anchors.fill: parent; onWheel: {} }

    ColumnLayout {
        id: rows
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Text { Layout.fillWidth: true; text: card.text("trip_report"); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Text {
                visible: card.closable
                text: "\u00D7"
                color: theme.textMuted
                font.pixelSize: 22
                Layout.preferredHeight: 18
                verticalAlignment: Text.AlignVCenter
                MouseArea { anchors.fill: parent; anchors.margins: -10; onClicked: card.closed() }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Text { Layout.fillWidth: true; text: card.report.place || ""; color: theme.textPrimary; font.family: "Open Sans"; font.pixelSize: 17; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Rectangle {
                Layout.preferredWidth: ratingLabel.implicitWidth + 20
                Layout.preferredHeight: 26
                radius: 13
                color: card.ratingColor(card.report)
                Text { id: ratingLabel; anchors.centerIn: parent; text: card.ratingName(card.report); color: theme.textOnPrimary; font.family: "Open Sans"; font.pixelSize: 12; font.weight: Font.DemiBold }
            }
        }
        Text { Layout.fillWidth: true; text: (card.report.startedAt || "") + "  \u00B7  " + (card.report.map || ""); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; elide: Text.ElideRight }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: theme.border }
        Repeater {
            model: [
                { key: "trip_duration", value: card.duration(card.report.seconds || 0), rating: -1 },
                { key: "trip_speed", value: (card.report.speed || 0).toFixed(2) + " m/s", rating: -1 }
            ].concat(card.report.checks || [], card.outageRows(card.report))
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Rectangle { Layout.preferredWidth: 8; Layout.preferredHeight: 8; radius: 4; color: modelData.rating >= 0 ? card.ratingColors[modelData.rating] : "transparent" }
                Text { Layout.fillWidth: true; text: card.text(modelData.key); color: theme.textBody; font.family: "Open Sans"; font.pixelSize: 13; elide: Text.ElideRight }
                Text { text: modelData.value; color: theme.textPrimary; font.family: "Open Sans"; font.pixelSize: 13; font.weight: Font.DemiBold }
            }
        }
        Text { visible: card.report.manual === true; Layout.fillWidth: true; text: card.text("trip_manual_note"); color: theme.textMuted; font.family: "Open Sans"; font.pixelSize: 12; wrapMode: Text.WordWrap }
        SmallButton { visible: card.closable; Layout.fillWidth: true; Layout.preferredHeight: 32; text: card.text("trip_details"); onClicked: card.detailsRequested() }
    }
}
