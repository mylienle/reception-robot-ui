#include "RobotMapImageProvider.h"

#include <QImage>

RobotMapImageProvider::RobotMapImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image),
      m_map(QStringLiteral(":/maps/map_b1.pgm"))
{
}

QImage RobotMapImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QImage map(id.compare(QStringLiteral("b2"), Qt::CaseInsensitive) == 0
                         ? QStringLiteral(":/maps/map_b2.pgm")
                         : QStringLiteral(":/maps/map_b1.pgm"));
    if (size != nullptr)
    {
        *size = map.size();
    }
    if (requestedSize.isValid())
    {
        return map.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return map;
}
