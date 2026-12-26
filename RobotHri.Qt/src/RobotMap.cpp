#include "RobotMap.h"

#include <QFile>
#include <QStringList>
#include <QtEndian>

namespace
{
QByteArray readResource(const QString &path)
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

    const QString yaml = QString::fromUtf8(readResource(QStringLiteral(":/maps/%1.yaml").arg(name)));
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

void RobotMap::loadStops()
{
    m_planner.load(readResource(QStringLiteral(":/maps/%1_config_wp.json").arg(m_name)));
}

bool RobotMap::isValid() const { return !m_name.isEmpty() && !m_image.isNull() && m_resolution > 0; }
QString RobotMap::name() const { return m_name; }
QImage RobotMap::image() const { return m_image; }
QStringList RobotMap::goalNames() const { return m_planner.goalNames(); }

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
