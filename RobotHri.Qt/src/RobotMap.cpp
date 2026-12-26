#include "RobotMap.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStringList>
#include <QtEndian>

namespace
{
QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QJsonObject routePoint(const QPointF &metres)
{
    const auto rounded = [](double value) { return QString::number(value, 'f', 3).toDouble(); };
    return {{QStringLiteral("x"), rounded(metres.x())}, {QStringLiteral("y"), rounded(metres.y())}};
}
}

bool RobotMap::isBundled(const QString &name)
{
    return name == QStringLiteral("b1_lab_map") || name == QStringLiteral("B2_map");
}

RobotMap RobotMap::bundled(const QString &name)
{
    RobotMap map;
    map.m_name = name;
    map.m_image = QImage(QStringLiteral(":/maps/%1.pgm").arg(name));

    const QString yaml = QString::fromUtf8(readFile(QStringLiteral(":/maps/%1.yaml").arg(name)));
    const QStringList lines = yaml.split(QLatin1Char('\n'));
    for (const QString &line : lines)
    {
        const QString value = line.section(QLatin1Char(':'), 1).trimmed();
        if (line.startsWith(QStringLiteral("resolution:")))
        {
            map.m_resolution = value.toDouble();
        }
        else if (line.startsWith(QStringLiteral("origin:")))
        {
            const QStringList origin = value.mid(1).split(QLatin1Char(','));
            map.m_origin = QPointF(origin.value(0).trimmed().toDouble(), origin.value(1).trimmed().toDouble());
        }
    }
    map.loadStops();
    return map;
}

RobotMap RobotMap::fromMessage(const QJsonObject &message)
{
    RobotMap map;
    map.m_name = message.value(QStringLiteral("name")).toString();
    map.m_resolution = message.value(QStringLiteral("resolution")).toDouble();
    map.m_origin = QPointF(message.value(QStringLiteral("origin_x")).toDouble(),
                           message.value(QStringLiteral("origin_y")).toDouble());

    QByteArray data = QByteArray::fromBase64(message.value(QStringLiteral("image")).toString().toLatin1());
    if (message.value(QStringLiteral("encoding")).toString() == QStringLiteral("zlib"))
    {
        // qUncompress() wants the size in front of the zlib data; it grows the buffer when needed.
        QByteArray size(4, '\0');
        qToBigEndian<quint32>(4 * 1024 * 1024, reinterpret_cast<uchar *>(size.data()));
        data = qUncompress(size + data);
    }
    map.m_image = QImage::fromData(data);
    map.loadStops();
    return map;
}

QString RobotMap::save(const QString &folder) const
{
    QImage image = m_image;
    const auto exact = [](double value) { return QString::number(value, 'g', 17); };
    image.setText(QStringLiteral("name"), m_name);
    image.setText(QStringLiteral("resolution"), exact(m_resolution));
    image.setText(QStringLiteral("origin_x"), exact(m_origin.x()));
    image.setText(QStringLiteral("origin_y"), exact(m_origin.y()));
    QByteArray data;
    QBuffer buffer(&data);
    if (!isValid() || !buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
    {
        return QString();
    }

    const QString name = QStringLiteral("map-%1.png")
        .arg(QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex().left(12)));
    QFile file(folder + QLatin1Char('/') + name);
    if (file.exists() && file.size() == data.size())
    {
        return name;
    }
    if (!QDir().mkpath(folder) || !file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
    {
        qWarning("Cannot write the map %s", qPrintable(file.fileName()));
        return QString();
    }
    return name;
}

RobotMap RobotMap::fromFile(const QString &path)
{
    RobotMap map;
    map.m_image = QImage(path);
    map.m_name = map.m_image.text(QStringLiteral("name"));
    map.m_resolution = map.m_image.text(QStringLiteral("resolution")).toDouble();
    map.m_origin = QPointF(map.m_image.text(QStringLiteral("origin_x")).toDouble(),
                           map.m_image.text(QStringLiteral("origin_y")).toDouble());
    map.loadStops();
    return map;
}

QString RobotMap::editedPointsPath(const QString &name)
{
    // The robot sends the name, so do not let it point outside the folder.
    static const QRegularExpression mapName(QStringLiteral("^[A-Za-z0-9_-]{1,40}$"));
    if (!mapName.match(name).hasMatch())
    {
        return QString();
    }
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/maps/%1_config_wp.json").arg(name);
}

QByteArray RobotMap::readPoints(const QString &name)
{
    const QString edited = editedPointsPath(name);
    if (!edited.isEmpty() && QFile::exists(edited))
    {
        return readFile(edited);
    }
    return readFile(QStringLiteral(":/maps/%1_config_wp.json").arg(name));
}

void RobotMap::loadStops() { m_planner.load(readPoints(m_name)); }

bool RobotMap::isValid() const { return !m_name.isEmpty() && !m_image.isNull() && m_resolution > 0; }
QString RobotMap::name() const { return m_name; }
QImage RobotMap::image() const { return m_image; }
QStringList RobotMap::goalNames() const { return m_planner.goalNames(); }
QVector<RoutePlanner::Point> RobotMap::visiblePoints() const { return m_planner.visiblePoints(); }

QVariantList RobotMap::shownPoints() const
{
    QVariantList result;
    const QVector<RoutePlanner::Point> points = visiblePoints();
    for (const RoutePlanner::Point &point : points)
    {
        QVariantMap shown = {{QStringLiteral("name"), point.name},
                             {QStringLiteral("x"), point.position.x()},
                             {QStringLiteral("y"), point.position.y()},
                             {QStringLiteral("isGoal"), point.isGoal}};
        double heading = 0;
        if (point.isGoal && goalHeading(point.name, &heading))
        {
            shown.insert(QStringLiteral("heading"), heading);
        }
        result.append(shown);
    }
    return result;
}

QPointF RobotMap::toPixel(const QPointF &metres) const
{
    if (m_resolution <= 0)
    {
        return QPointF();
    }
    return QPointF((metres.x() - m_origin.x()) / m_resolution,
                   m_image.height() - (metres.y() - m_origin.y()) / m_resolution);
}

QPointF RobotMap::toMetres(const QPointF &pixel) const
{
    return QPointF(m_origin.x() + pixel.x() * m_resolution,
                   m_origin.y() + (m_image.height() - pixel.y()) * m_resolution);
}

bool RobotMap::pointPosition(const QString &name, QPointF *metres) const
{
    QPointF pixel;
    if (!m_planner.position(name, &pixel))
    {
        return false;
    }
    *metres = toMetres(pixel);
    return true;
}

bool RobotMap::goalHeading(const QString &name, double *degrees) const
{
    if (!m_planner.hasHeading(name))
    {
        return false;
    }
    *degrees = m_planner.heading(name);
    return true;
}

QJsonArray RobotMap::route(const QPointF &robotMetres, const QString &goal) const
{
    QVector<QPointF> path = m_planner.findPath(toPixel(robotMetres), goal);
    if (path.isEmpty())
    {
        return {};
    }

    path.removeFirst();
    QJsonArray points = {routePoint(robotMetres)};
    for (const QPointF &pixel : path)
    {
        points.append(routePoint(toMetres(pixel)));
    }
    if (m_planner.hasHeading(goal))
    {
        // The robot turns to this heading (degrees, map frame) after the last point.
        QJsonObject last = points.last().toObject();
        last.insert(QStringLiteral("yaw"), m_planner.heading(goal));
        points.replace(points.size() - 1, last);
    }
    return points;
}
