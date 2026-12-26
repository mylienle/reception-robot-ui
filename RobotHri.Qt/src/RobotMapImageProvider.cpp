#include "RobotMapImageProvider.h"
#include "RobotService.h"

#include <QImage>

RobotMapImageProvider::RobotMapImageProvider(const RobotService *service)
    : QQuickImageProvider(QQuickImageProvider::Image), m_service(service)
{
}

// "b1" and "b2" are the maps in the app, any other id is the map in use. Only for Image items
// without "asynchronous", so this runs on the same thread as RobotService.
QImage RobotMapImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QImage map = id == QStringLiteral("b1") ? QImage(QStringLiteral(":/maps/b1_lab_map.pgm"))
        : id == QStringLiteral("b2") ? QImage(QStringLiteral(":/maps/B2_map.pgm"))
                                     : m_service->mapImage();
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
