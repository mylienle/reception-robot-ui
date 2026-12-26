#pragma once

#include "RoutePlanner.h"

#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QString>

// A map of the robot with its stops, as the Admin GUI uses it (robot_maps.py, location.py).
class RobotMap
{
public:
    // Maps whose image is part of the app: b1_lab_map and B2_map.
    static bool isBundled(const QString &name);
    static RobotMap bundled(const QString &name);
    // Any other map: its image comes from the robot on robot/map_image.
    static RobotMap fromMessage(const QJsonObject &message);

    bool isValid() const;
    QString name() const;
    QImage image() const;
    QStringList goalNames() const;
    QPointF toPixel(const QPointF &metres) const;
    QPointF toMetres(const QPointF &pixel) const;

    // Payload for robot/waypoints; empty when there is no route.
    QJsonArray route(const QPointF &robotMetres, const QString &goal) const;

private:
    void loadStops();

    QString m_name;
    QImage m_image;
    double m_resolution = 0;
    QPointF m_origin;
    RoutePlanner m_planner;
};
