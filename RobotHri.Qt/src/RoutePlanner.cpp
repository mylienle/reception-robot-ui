#include "RoutePlanner.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
// Closer than this to a point, the robot counts as standing on it.
constexpr double SnapDistance = 8.0;

double distanceBetween(const QPointF &a, const QPointF &b)
{
    return std::hypot(a.x() - b.x(), a.y() - b.y());
}

QStringList successors(const QString &node, const QJsonObject &connections,
                       const QHash<QString, QPointF> &nodes, const QStringList &excluded,
                       QStringList visited)
{
    QStringList result;
    const QJsonArray neighbours = connections.value(node).toArray();
    for (const QJsonValue &value : neighbours)
    {
        const QString neighbour = value.toString();
        if (visited.contains(neighbour) || !nodes.contains(neighbour))
        {
            continue;
        }
        if (excluded.contains(neighbour))
        {
            // Skipped point: connect straight to the points after it.
            result += successors(neighbour, connections, nodes, excluded, visited + QStringList(neighbour));
        }
        else
        {
            result.append(neighbour);
        }
    }
    return result;
}
}

// QJsonObject sorts its keys. The file order matters for the stop buttons and when two points
// have the same position (wp12 and Href on B1), so read it back from the text.
QStringList RoutePlanner::namesInFileOrder(const QByteArray &json, const QString &section)
{
    const auto quoted = [](const QString &name) { return QByteArray("\"" + name.toUtf8() + "\""); };
    const int start = static_cast<int>(json.indexOf(quoted(section))) + section.toUtf8().size() + 2;
    QStringList keys = QJsonDocument::fromJson(json).object().value(section).toObject().keys();
    std::stable_sort(keys.begin(), keys.end(), [&](const QString &a, const QString &b) {
        return json.indexOf(quoted(a), start) < json.indexOf(quoted(b), start);
    });
    return keys;
}

bool RoutePlanner::load(const QByteArray &json)
{
    *this = RoutePlanner();
    const QJsonObject config = QJsonDocument::fromJson(json).object();
    const QStringList sections = {QStringLiteral("waypoints"), QStringLiteral("goals")};
    for (const QString &section : sections)
    {
        const QJsonObject points = config.value(section).toObject();
        const QStringList names = namesInFileOrder(json, section);
        for (const QString &name : names)
        {
            const QJsonArray position = points.value(name).toArray();
            if (position.size() < 2)
            {
                continue;
            }
            if (!m_nodes.contains(name))
            {
                m_nodeNames.append(name);
            }
            m_nodes.insert(name, QPointF(position.at(0).toDouble(), position.at(1).toDouble()));
            if (section == QStringLiteral("goals"))
            {
                m_goalNames.append(name);
            }
        }
    }

    const QJsonArray excluded = config.value(QStringLiteral("route_excluded_waypoints")).toArray();
    for (const QJsonValue &value : excluded)
    {
        m_excluded.append(value.toString());
    }

    const QJsonArray hidden = config.value(QStringLiteral("hidden_waypoints")).toArray();
    for (const QJsonValue &value : hidden)
    {
        m_hidden.append(value.toString());
    }

    const QJsonObject headings = config.value(QStringLiteral("goal_headings")).toObject();
    for (auto it = headings.constBegin(); it != headings.constEnd(); ++it)
    {
        if (it.value().isDouble())
        {
            m_headings.insert(it.key(), it.value().toDouble());
        }
    }

    const QJsonObject connections = config.value(QStringLiteral("connections")).toObject();
    for (auto it = connections.constBegin(); it != connections.constEnd(); ++it)
    {
        if (!m_nodes.contains(it.key()) || m_excluded.contains(it.key()))
        {
            continue;
        }
        const QStringList targets = successors(it.key(), connections, m_nodes, m_excluded, {it.key()});
        for (const QString &target : targets)
        {
            Edge edge;
            edge.target = target;
            edge.distance = distanceBetween(m_nodes.value(it.key()), m_nodes.value(target));
            m_edges[it.key()].append(edge);
            m_edges[target]; // also a known point when no edge leaves it
        }
    }
    return !m_goalNames.isEmpty();
}

QStringList RoutePlanner::goalNames() const { return m_goalNames; }
bool RoutePlanner::position(const QString &name, QPointF *pixel) const
{
    if (!m_nodes.contains(name))
    {
        return false;
    }
    *pixel = m_nodes.value(name);
    return true;
}

bool RoutePlanner::hasHeading(const QString &goal) const { return m_headings.contains(goal); }
double RoutePlanner::heading(const QString &goal) const { return m_headings.value(goal); }

QVector<RoutePlanner::Point> RoutePlanner::visiblePoints() const
{
    QVector<Point> points;
    for (const QString &name : m_nodeNames)
    {
        const bool isGoal = m_goalNames.contains(name);
        if (!isGoal && m_hidden.contains(name))
        {
            continue;
        }
        Point point;
        point.name = name;
        point.position = m_nodes.value(name);
        point.isGoal = isGoal;
        points.append(point);
    }
    return points;
}

QVector<QPointF> RoutePlanner::findPath(const QPointF &start, const QString &goal) const
{
    QString first;
    double firstDistance = std::numeric_limits<double>::infinity();
    for (const QString &name : m_nodeNames)
    {
        const double distance = distanceBetween(start, m_nodes.value(name));
        if (!m_excluded.contains(name) && distance < firstDistance)
        {
            first = name;
            firstDistance = distance;
        }
    }
    const bool snapped = firstDistance <= SnapDistance;
    if (first.isEmpty() || !m_nodes.contains(goal) || (snapped && !m_edges.contains(first)))
    {
        return {};
    }

    // Dijkstra from the point nearest to the robot.
    QHash<QString, double> distances;
    QHash<QString, QString> previous;
    QSet<QString> done;
    distances.insert(first, 0);
    while (!done.contains(goal))
    {
        QString current;
        double shortest = std::numeric_limits<double>::infinity();
        for (auto it = distances.constBegin(); it != distances.constEnd(); ++it)
        {
            if (!done.contains(it.key()) && it.value() < shortest)
            {
                current = it.key();
                shortest = it.value();
            }
        }
        if (current.isEmpty())
        {
            return {};
        }

        done.insert(current);
        const QVector<Edge> edges = m_edges.value(current);
        for (const Edge &edge : edges)
        {
            const double distance = shortest + edge.distance;
            if (distance < distances.value(edge.target, std::numeric_limits<double>::infinity()))
            {
                distances.insert(edge.target, distance);
                previous.insert(edge.target, current);
            }
        }
    }

    QVector<QPointF> path;
    for (QString name = goal; !name.isEmpty(); name = previous.value(name))
    {
        path.prepend(m_nodes.value(name));
    }
    path.prepend(start);
    return path;
}
