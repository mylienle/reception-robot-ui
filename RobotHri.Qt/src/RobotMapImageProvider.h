#pragma once

#include <QQuickImageProvider>

class RobotService;

class RobotMapImageProvider final : public QQuickImageProvider
{
public:
    explicit RobotMapImageProvider(const RobotService *service);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    const RobotService *m_service;
};
