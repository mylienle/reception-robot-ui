#include "RobotMapImageProvider.h"
#include "CameraFeed.h"
#include "PointEditor.h"
#include "RobotControl.h"
#include "RobotService.h"
#include "TripLog.h"

#include <QColor>
#include <QImage>
#include <QVector>

namespace
{
QRgb between(const QColor &from, const QColor &to, double part)
{
    const auto mix = [part](int a, int b) { return qRound(a + (b - a) * part); };
    return qRgb(mix(from.red(), to.red()), mix(from.green(), to.green()), mix(from.blue(), to.blue()));
}

// The robot sends black walls on grey. Give the map the soft colours of the app.
QImage inAppColours(const QImage &map)
{
    if (map.isNull())
    {
        return map;
    }
    constexpr int UnknownGrey = 205;
    const QColor wall(QStringLiteral("#5b7391"));
    const QColor unknown(QStringLiteral("#e9eff7"));
    const QColor open(QStringLiteral("#ffffff"));
    QVector<QRgb> colours;
    for (int grey = 0; grey < 256; ++grey)
    {
        colours.append(grey <= UnknownGrey
            ? between(wall, unknown, static_cast<double>(grey) / UnknownGrey)
            : between(unknown, open, qMin(1.0, static_cast<double>(grey - UnknownGrey) / (254 - UnknownGrey))));
    }

    const QImage grey = map.convertToFormat(QImage::Format_Grayscale8);
    QImage result(grey.size(), QImage::Format_RGB32);
    for (int y = 0; y < grey.height(); ++y)
    {
        const uchar *from = grey.constScanLine(y);
        QRgb *to = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < grey.width(); ++x)
        {
            to[x] = colours.at(from[x]);
        }
    }
    return result;
}
}

RobotMapImageProvider::RobotMapImageProvider(const RobotService *service, const RobotControl *control,
                                             const PointEditor *editor, const CameraFeed *camera)
    : QQuickImageProvider(QQuickImageProvider::Image),
      m_service(service), m_control(control), m_editor(editor), m_camera(camera)
{
}

// "b1" and "b2" are the maps in the app; "scan/", "editor/" and "camera/" say what they show;
// "trip/" is followed by the map file of a trip report; any other id is the map in use. Only for Image items without "asynchronous", so this runs on the same
// thread as RobotService.
QImage RobotMapImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QImage image = id.startsWith(QStringLiteral("camera/")) ? m_camera->image()
        : inAppColours(id == QStringLiteral("b1") ? QImage(QStringLiteral(":/maps/b1_lab_map.pgm"))
            : id == QStringLiteral("b2") ? QImage(QStringLiteral(":/maps/B2_map.pgm"))
            : id.startsWith(QStringLiteral("scan/")) ? m_control->scanImage()
            : id.startsWith(QStringLiteral("trip/")) ? QImage(TripLog::folder() + id.mid(4))
            : id.startsWith(QStringLiteral("editor/")) ? m_editor->image()
                                                       : m_service->mapImage());
    if (size != nullptr)
    {
        *size = image.size();
    }
    if (requestedSize.isValid() && !image.isNull())
    {
        return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return image;
}
