#pragma once

#include "RoutePlanner.h"

#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QVariantList>

// A map of the robot with its stops, as the Admin GUI uses it (robot_maps.py, location.py).
class RobotMap
{
public:
    // Maps whose image is part of the app: b1_lab_map and B2_map.
    static bool isBundled(const QString &name);
    static RobotMap bundled(const QString &name);
    // Any other map: its image comes from the robot on robot/map_image.
    static RobotMap fromMessage(const QJsonObject &message);
    // A map written by save(), with the stops of today.
    static RobotMap fromFile(const QString &path);
    // Keeps the image and its place in the world as one PNG file in the folder, for the trip
    // reports: the robot may delete or scan the map again. The same map gives the same file.
    // Returns the file name, empty when it cannot be written.
    QString save(const QString &folder) const;

    // Points edited on this device replace the ones in the app. Empty for a name that is no map name.
    static QString editedPointsPath(const QString &name);
    static QByteArray readPoints(const QString &name);
    void loadStops();

    bool isValid() const;
    QString name() const;
    QImage image() const;
    QStringList goalNames() const;
    QVector<RoutePlanner::Point> visiblePoints() const;
    // The visible points for RobotMapView.qml.
    QVariantList shownPoints() const;
    QPointF toPixel(const QPointF &metres) const;
    QPointF toMetres(const QPointF &pixel) const;
    bool pointPosition(const QString &name, QPointF *metres) const;
    // Degrees, map frame, counterclockwise from +x; false for a stop without a heading.
    bool goalHeading(const QString &name, double *degrees) const;

    // Payload for robot/waypoints; empty when there is no route.
    QJsonArray route(const QPointF &robotMetres, const QString &goal) const;

private:
    QString m_name;
    QImage m_image;
    double m_resolution = 0;
    QPointF m_origin;
    RoutePlanner m_planner;
};
