#include "PointEditor.h"
#include "RobotService.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

#include <cmath>
#include <functional>

namespace
{
double distanceBetween(const QPointF &a, const QPointF &b)
{
    return std::hypot(a.x() - b.x(), a.y() - b.y());
}

QByteArray jsonValue(const QJsonValue &value)
{
    const QByteArray array = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return array.mid(1, array.size() - 2);
}

QStringList stringList(const QJsonValue &value)
{
    QStringList result;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &item : array)
    {
        result.append(item.toString());
    }
    return result;
}
}

PointEditor::PointEditor(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
}

QString PointEditor::mapName() const { return m_map.name(); }
QString PointEditor::imageId() const { return QStringLiteral("editor/%1").arg(m_revision); }
QImage PointEditor::image() const { return m_map.image(); }
int PointEditor::mapWidth() const { return m_map.image().width(); }
int PointEditor::mapHeight() const { return m_map.image().height(); }
QString PointEditor::tool() const { return m_tool; }
QString PointEditor::selected() const { return m_selected; }
bool PointEditor::changed() const { return !m_undo.isEmpty(); }
bool PointEditor::canUndo() const { return !m_undo.isEmpty(); }

void PointEditor::setTool(const QString &tool)
{
    if (m_tool != tool)
    {
        m_tool = tool;
        select(QString());
        emit toolChanged();
    }
}

QVariantList PointEditor::points() const
{
    QVariantList result;
    const QStringList names = m_data.waypoints + m_data.goals;
    for (const QString &name : names)
    {
        const QPointF position = m_data.positions.value(name);
        QVariantMap point = {{QStringLiteral("name"), name},
                             {QStringLiteral("x"), position.x()},
                             {QStringLiteral("y"), position.y()},
                             {QStringLiteral("isGoal"), m_data.goals.contains(name)}};
        if (m_data.headings.contains(name))
        {
            point.insert(QStringLiteral("heading"), m_data.headings.value(name));
        }
        result.append(point);
    }
    return result;
}

QVariantList PointEditor::links() const
{
    QVariantList result;
    for (auto it = m_data.links.constBegin(); it != m_data.links.constEnd(); ++it)
    {
        for (const QString &target : it.value())
        {
            // Draw a connection in both directions once.
            if (m_data.positions.contains(it.key()) && m_data.positions.contains(target)
                && (it.key() < target || !m_data.links.value(target).contains(it.key())))
            {
                result.append(QVariant(QVariantList{m_data.positions.value(it.key()), m_data.positions.value(target)}));
            }
        }
    }
    return result;
}

QString PointEditor::problem() const
{
    if (m_service->navigating())
    {
        return QStringLiteral("points_navigating");
    }
    if (m_service->map().name() != m_service->wantedMap() || !m_service->map().isValid())
    {
        return QStringLiteral("nav_map_loading");
    }
    return RobotMap::editedPointsPath(m_service->map().name()).isEmpty() ? QStringLiteral("scan_name_invalid") : QString();
}

bool PointEditor::open()
{
    if (!problem().isEmpty())
    {
        return false;
    }

    m_map = m_service->map();
    ++m_revision;
    m_data = Data();
    m_undo.clear();
    m_selected.clear();
    m_tool = QStringLiteral("stop");

    const QByteArray json = RobotMap::readPoints(m_map.name());
    m_file = QJsonDocument::fromJson(json).object();
    m_data.waypoints = RoutePlanner::namesInFileOrder(json, QStringLiteral("waypoints"));
    m_data.goals = RoutePlanner::namesInFileOrder(json, QStringLiteral("goals"));
    const auto readPositions = [this](const QString &section) {
        const QJsonObject points = m_file.value(section).toObject();
        for (auto it = points.constBegin(); it != points.constEnd(); ++it)
        {
            const QJsonArray position = it.value().toArray();
            m_data.positions.insert(it.key(), QPointF(position.at(0).toDouble(), position.at(1).toDouble()));
        }
    };
    readPositions(QStringLiteral("waypoints"));
    readPositions(QStringLiteral("goals"));
    const QJsonObject links = m_file.value(QStringLiteral("connections")).toObject();
    for (auto it = links.constBegin(); it != links.constEnd(); ++it)
    {
        m_data.links.insert(it.key(), stringList(it.value()));
    }
    const QJsonObject headings = m_file.value(QStringLiteral("goal_headings")).toObject();
    for (auto it = headings.constBegin(); it != headings.constEnd(); ++it)
    {
        m_data.headings.insert(it.key(), it.value().toDouble());
    }
    m_data.hidden = stringList(m_file.value(QStringLiteral("hidden_waypoints")));
    m_data.excluded = stringList(m_file.value(QStringLiteral("route_excluded_waypoints")));

    emit opened();
    emit toolChanged();
    emit selectedChanged();
    emit pointsChanged();
    return true;
}

void PointEditor::tap(double x, double y, double radius)
{
    const QPointF position(x, y);
    const QString name = pointAt(position, radius);
    const bool onMap = x >= 0 && y >= 0 && x < mapWidth() && y < mapHeight();

    if (m_tool == QStringLiteral("stop"))
    {
        if (name.isEmpty() && onMap)
        {
            m_newStop = position;
            emit stopNameNeeded();
        }
    }
    else if (m_tool == QStringLiteral("point"))
    {
        if (name.isEmpty() && onMap)
        {
            int number = 1;
            while (m_data.positions.contains(QStringLiteral("wp%1").arg(number)))
            {
                ++number;
            }
            rememberForUndo();
            const QString added = QStringLiteral("wp%1").arg(number);
            m_data.waypoints.append(added);
            m_data.positions.insert(added, QPointF(qRound(x), qRound(y)));
            emit pointsChanged();
        }
    }
    else if (m_tool == QStringLiteral("connect"))
    {
        if (!m_selected.isEmpty() && !name.isEmpty() && name != m_selected)
        {
            rememberForUndo();
            toggleLink(m_selected, name);
            select(QString());
            emit pointsChanged();
        }
        else
        {
            select(name == m_selected ? QString() : name);
        }
    }
    else if (m_tool == QStringLiteral("heading"))
    {
        if (name == m_selected && m_data.headings.contains(name))
        {
            rememberForUndo();
            m_data.headings.remove(name);
            emit pointsChanged();
        }
        else if (m_data.goals.contains(name))
        {
            select(name == m_selected ? QString() : name);
        }
        else if (!m_selected.isEmpty())
        {
            aim(m_selected, x, y);
        }
    }
    else if (m_tool == QStringLiteral("move"))
    {
        if (m_selected.isEmpty())
        {
            select(name);
        }
        else
        {
            if (name != m_selected && onMap)
            {
                rememberForUndo();
                m_data.positions.insert(m_selected, QPointF(qRound(x), qRound(y)));
                emit pointsChanged();
            }
            select(QString());
        }
    }
    else if (m_tool == QStringLiteral("delete") && !name.isEmpty())
    {
        rememberForUndo();
        removePoint(name);
        emit pointsChanged();
    }
}

void PointEditor::aim(const QString &stop, double x, double y)
{
    const QPointF direction = QPointF(x, y) - m_data.positions.value(stop);
    if (!m_data.goals.contains(stop) || direction.isNull())
    {
        return;
    }
    rememberForUndo();
    const double degrees = std::atan2(-direction.y(), direction.x()) * 180.0 / std::acos(-1.0);
    m_data.headings.insert(stop, (qRound(degrees) + 360) % 360);
    select(stop);
    emit pointsChanged();
}

QString PointEditor::suggestedStopName() const
{
    return m_data.positions.contains(QStringLiteral("Home")) ? QString() : QStringLiteral("Home");
}

QString PointEditor::addStop(const QString &name)
{
    // Quotes and backslashes would break the search for the file order.
    static const QRegularExpression stopName(QStringLiteral("^[^\\s\"\\\\][^\"\\\\]{0,19}$"));
    if (!stopName.match(name).hasMatch() || name == QStringLiteral("START_VIRTUAL"))
    {
        return QStringLiteral("points_name_invalid");
    }
    if (m_data.positions.contains(name))
    {
        return QStringLiteral("points_name_used");
    }
    rememberForUndo();
    m_data.goals.append(name);
    m_data.positions.insert(name, QPointF(qRound(m_newStop.x()), qRound(m_newStop.y())));
    emit pointsChanged();
    return QString();
}

void PointEditor::undo()
{
    if (!m_undo.isEmpty())
    {
        m_data = m_undo.takeLast();
        select(QString());
        emit pointsChanged();
    }
}

QStringList PointEditor::warnings() const
{
    QStringList result;
    if (!m_data.goals.contains(QStringLiteral("Home")))
    {
        result.append(m_service->t(QStringLiteral("points_no_home")));
    }

    QSet<QString> connected;
    for (auto it = m_data.links.constBegin(); it != m_data.links.constEnd(); ++it)
    {
        for (const QString &target : it.value())
        {
            connected.insert(it.key());
            connected.insert(target);
        }
    }
    QStringList alone;
    for (const QString &goal : m_data.goals)
    {
        if (!connected.contains(goal))
        {
            alone.append(goal);
        }
    }
    if (!alone.isEmpty())
    {
        result.append(m_service->t(QStringLiteral("points_unconnected"))
                          .replace(QStringLiteral("{stops}"), alone.join(QStringLiteral(", "))));
    }
    return result;
}

bool PointEditor::save()
{
    const QString path = RobotMap::editedPointsPath(m_map.name());
    QSaveFile file(path);
    const QByteArray json = toJson();
    if (!QDir().mkpath(QFileInfo(path).path()) || !file.open(QIODevice::WriteOnly)
        || file.write(json) != json.size() || !file.commit())
    {
        return false;
    }
    m_undo.clear();
    emit pointsChanged();
    m_service->reloadPoints();
    return true;
}

QString PointEditor::pointAt(const QPointF &position, double radius) const
{
    QString nearest;
    double nearestDistance = radius;
    // Stops last, so a stop wins from a path point on the same place.
    const QStringList names = m_data.waypoints + m_data.goals;
    for (const QString &name : names)
    {
        const double distance = distanceBetween(position, m_data.positions.value(name));
        if (distance <= nearestDistance)
        {
            nearest = name;
            nearestDistance = distance;
        }
    }
    return nearest;
}

void PointEditor::select(const QString &name)
{
    if (m_selected != name)
    {
        m_selected = name;
        emit selectedChanged();
    }
}

void PointEditor::rememberForUndo() { m_undo.append(m_data); }

void PointEditor::removePoint(const QString &name)
{
    m_data.waypoints.removeAll(name);
    m_data.goals.removeAll(name);
    m_data.positions.remove(name);
    m_data.headings.remove(name);
    m_data.hidden.removeAll(name);
    m_data.excluded.removeAll(name);
    m_data.links.remove(name);
    for (QStringList &targets : m_data.links)
    {
        targets.removeAll(name);
    }
}

void PointEditor::toggleLink(const QString &from, const QString &to)
{
    if (m_data.links.value(from).contains(to) || m_data.links.value(to).contains(from))
    {
        m_data.links[from].removeAll(to);
        m_data.links[to].removeAll(from);
    }
    else
    {
        m_data.links[from].append(to);
        m_data.links[to].append(from);
    }
}

// Written by hand: QJsonDocument would sort the names, and the order of the stops is the order of
// the buttons.
QByteArray PointEditor::toJson() const
{
    const auto position = [this](const QString &name) {
        const QPointF point = m_data.positions.value(name);
        return QJsonValue(QJsonArray{point.x(), point.y()});
    };
    const auto section = [](const QStringList &names, const std::function<QJsonValue(const QString &)> &value) {
        QByteArray text = "{";
        for (int i = 0; i < names.size(); ++i)
        {
            text += (i == 0 ? "\n    " : ",\n    ") + jsonValue(names.at(i)) + ": " + jsonValue(value(names.at(i)));
        }
        return text + (names.isEmpty() ? "}" : "\n  }");
    };

    const QStringList all = m_data.waypoints + m_data.goals;
    QStringList linked;
    QStringList turned;
    for (const QString &name : all)
    {
        if (!m_data.links.value(name).isEmpty())
        {
            linked.append(name);
        }
        if (m_data.headings.contains(name))
        {
            turned.append(name);
        }
    }

    QByteArray json = "{\n  \"waypoints\": " + section(m_data.waypoints, position);
    json += ",\n  \"goals\": " + section(m_data.goals, position);
    json += ",\n  \"connections\": " + section(linked, [this](const QString &name) {
        return QJsonValue(QJsonArray::fromStringList(m_data.links.value(name)));
    });
    json += ",\n  \"goal_headings\": " + section(turned, [this](const QString &name) {
        return QJsonValue(m_data.headings.value(name));
    });
    json += ",\n  \"hidden_waypoints\": " + jsonValue(QJsonArray::fromStringList(m_data.hidden));
    json += ",\n  \"route_excluded_waypoints\": " + jsonValue(QJsonArray::fromStringList(m_data.excluded));

    const QStringList written = {QStringLiteral("waypoints"), QStringLiteral("goals"), QStringLiteral("connections"),
                                 QStringLiteral("goal_headings"), QStringLiteral("hidden_waypoints"),
                                 QStringLiteral("route_excluded_waypoints")};
    for (auto it = m_file.constBegin(); it != m_file.constEnd(); ++it)
    {
        if (!written.contains(it.key()))
        {
            json += ",\n  " + jsonValue(it.key()) + ": " + jsonValue(it.value());
        }
    }
    return json + "\n}\n";
}
