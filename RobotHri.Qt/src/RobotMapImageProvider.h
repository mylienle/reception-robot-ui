#pragma once

#include <QQuickImageProvider>

class RobotMapImageProvider final : public QQuickImageProvider
{
public:
    RobotMapImageProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    QImage m_map;
};
