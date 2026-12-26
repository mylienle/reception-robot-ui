#pragma once

#include <QByteArray>
#include <QHash>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>

// Same route rules as PathPlanner in RECEPTION_ADMIN_GUI (pathplanning_fixedwp.py).
// All positions are map pixels.
class RoutePlanner
{
public:
    struct Point
    {
        QString name;
        QPointF position;
        bool isGoal = false;
    };

    bool load(const QByteArray &json);
    static QStringList namesInFileOrder(const QByteArray &json, const QString &section);

    // Everything the map shows, without the file's hidden_waypoints.
    QVector<Point> visiblePoints() const;

    // Stops in the order of the waypoint file, as the Admin GUI shows them.
    QStringList goalNames() const;
    bool position(const QString &name, QPointF *pixel) const;
    bool hasHeading(const QString &goal) const;
    double heading(const QString &goal) const;

    // The start followed by every point to drive to; empty when there is no route.
    QVector<QPointF> findPath(const QPointF &start, const QString &goal) const;

private:
    struct Edge
    {
        QString target;
        double distance = 0;
    };

    QStringList m_goalNames;
    QStringList m_nodeNames;
    QStringList m_excluded;
    QStringList m_hidden;
    QHash<QString, QPointF> m_nodes;
    QHash<QString, QVector<Edge>> m_edges;
    QHash<QString, double> m_headings;
};
