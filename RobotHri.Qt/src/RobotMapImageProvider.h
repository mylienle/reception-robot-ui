#pragma once

#include <QQuickImageProvider>

class CameraFeed;
class PointEditor;
class RobotControl;
class RobotService;

class RobotMapImageProvider final : public QQuickImageProvider
{
public:
    RobotMapImageProvider(const RobotService *service, const RobotControl *control,
                          const PointEditor *editor, const CameraFeed *camera);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    const RobotService *m_service;
    const RobotControl *m_control;
    const PointEditor *m_editor;
    const CameraFeed *m_camera;
};
