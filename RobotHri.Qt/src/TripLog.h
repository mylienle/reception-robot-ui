#pragma once

#include "RobotMap.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QVariantList>
#include <QVector>

// Writes one CSV file per trip with the driven and the planned position, like logger.py of the
// Admin GUI, and a rated report of the trip. All positions are metres.
class TripLog
{
public:
    static QString folder();
    // Reports of earlier trips, newest first.
    static QVariantList readReports();
    // For the charts of one report: "errors" and "speeds" as points (seconds since the start,
    // value), and "limit", the largest error that is still rated good. Empty without a CSV file.
    static QVariantMap readSamples(const QVariantMap &report);

    // The drive of one report for RobotMapView.qml: "source" (the image of RobotMapImageProvider),
    // "width", "height", "points", "plannedPath" and "travelledPath" in map pixels. Empty when the
    // map or the positions of the trip were not kept.
    static QVariantMap readJourney(const QVariantMap &report);

    void start(const RobotMap &map, const QString &place, const QVector<QPointF> &plan);
    void addPosition(const QPointF &actual);
    // The connection to the broker was lost or is back.
    void setConnected(bool connected);
    // The robot was driven by hand during the trip.
    void noteManualDrive();
    // Writes the files and returns the report. headingError is in degrees, negative for a stop
    // without a heading.
    QJsonObject finish(bool arrived, double headingError = -1);

private:
    struct Row
    {
        QString time;
        QPointF actual;
        QPointF planned;
        double error = 0;
    };

    // A time without positions, in seconds since the start of the trip.
    struct Outage
    {
        double from;
        double to;
        bool disconnected; // otherwise connected, but the robot sent nothing
    };

    double elapsedSeconds() const;
    void noteSilence();
    // Returns the path of the file below folder(), empty when it cannot be written.
    QString writeRows(double averageError, double maximumError) const;

    RobotMap m_map;
    QString m_place;
    QVector<QPointF> m_plan;
    int m_segment = 0;
    QVector<Row> m_rows;
    QDateTime m_startedAt;
    QElapsedTimer m_duration;
    QVector<Outage> m_outages;
    double m_lastHeard = 0;
    double m_disconnectedAt = -1; // negative while connected
    double m_drivenMetres = 0;
    QPointF m_lastCounted;
    bool m_manualDrive = false;
};
