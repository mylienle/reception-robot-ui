#include "RobotControl.h"
#include "RobotService.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QRegularExpression>

namespace
{
constexpr int AnswerTimeoutMs = 10000;
constexpr int ClockDifferenceSeconds = 30; // between the robot and this device
}

RobotControl::RobotControl(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    m_waiting.setSingleShot(true);
    m_waiting.setInterval(AnswerTimeoutMs);
    connect(&m_waiting, &QTimer::timeout, this, &RobotControl::stateChanged);
    connect(service, &RobotService::robotStateChanged, this, &RobotControl::readState);
    connect(service, &RobotService::connectionChanged, this, &RobotControl::stateChanged);
    connect(service, &RobotService::mapChanged, this, &RobotControl::stateChanged);
    connect(service, &RobotService::scanMapReceived, this, &RobotControl::readScan);
    connect(service, &RobotService::scanPoseReceived, this, &RobotControl::readScanPose);
    connect(service, &RobotService::manualDriveChanged, this, &RobotControl::manualChanged);
    connect(service, &RobotService::homeAngleChanged, this, &RobotControl::homeAngleChanged);
}

QString RobotControl::state() const
{
    const QString state = m_state.value(QStringLiteral("state")).toString();
    return !m_service->isConnected() || state.isEmpty() ? QStringLiteral("offline") : state;
}

QString RobotControl::mode() const { return m_state.value(QStringLiteral("mode")).toString(); }
QString RobotControl::runningMap() const { return m_state.value(QStringLiteral("map")).toString(); }
QString RobotControl::message() const { return m_state.value(QStringLiteral("message")).toString(); }
QStringList RobotControl::maps() const { return m_maps; }
QString RobotControl::chosenMap() const { return m_service->wantedMap(); }

bool RobotControl::canStart() const
{
    return !m_waiting.isActive() && (state() == QStringLiteral("idle") || state() == QStringLiteral("error"));
}

bool RobotControl::canStop() const
{
    return !m_waiting.isActive() && (state() == QStringLiteral("starting") || state() == QStringLiteral("running"));
}

bool RobotControl::scanning() const
{
    return mode() == QStringLiteral("mapping")
        && (state() == QStringLiteral("starting") || state() == QStringLiteral("running"));
}

bool RobotControl::canSaveScan() const
{
    return scanning() && state() == QStringLiteral("running") && !m_waiting.isActive()
        && !m_state.value(QStringLiteral("saving")).toBool();
}

bool RobotControl::scanSaved() const { return m_scanSaved; }
QString RobotControl::result() const { return m_result; }
bool RobotControl::resultOk() const { return m_resultOk; }
QString RobotControl::scanImageId() const { return QStringLiteral("scan/%1").arg(m_scanRevision); }
QImage RobotControl::scanImage() const { return m_scan; }
int RobotControl::scanWidth() const { return m_scan.width(); }
int RobotControl::scanHeight() const { return m_scan.height(); }
bool RobotControl::scanPoseKnown() const { return m_scanPoseKnown && m_scanResolution > 0; }

double RobotControl::scanRobotX() const
{
    return m_scanResolution > 0 ? (m_scanPose.x() - m_scanOrigin.x()) / m_scanResolution : 0;
}

double RobotControl::scanRobotY() const
{
    return m_scanResolution > 0 ? m_scan.height() - (m_scanPose.y() - m_scanOrigin.y()) / m_scanResolution : 0;
}

double RobotControl::scanRobotHeading() const { return m_scanHeading; }
bool RobotControl::manual() const { return m_service->manualDrive(); }
void RobotControl::setManual(bool manual) { m_service->setManualDrive(manual); }
int RobotControl::homeAngle() const { return m_service->homeAngle(); }
QString RobotControl::logFolder() const { return QDir::toNativeSeparators(TripLog::folder()); }

void RobotControl::chooseMap(const QString &name)
{
    m_service->pickMap(name);
    emit stateChanged();
}

bool RobotControl::canDelete(const QString &name) const { return canStart() && !RobotMap::isBundled(name); }

void RobotControl::start()
{
    if (canStart() && m_maps.contains(chosenMap()))
    {
        send({{QStringLiteral("cmd"), QStringLiteral("start_nav")}, {QStringLiteral("map"), chosenMap()}});
    }
}

void RobotControl::stop()
{
    if (canStop())
    {
        m_service->cancelNavigation();
        send({{QStringLiteral("cmd"), QStringLiteral("stop")}});
    }
}

void RobotControl::startScan()
{
    if (!canStart() || !send({{QStringLiteral("cmd"), QStringLiteral("start_mapping")}}))
    {
        return;
    }
    m_scan = QImage();
    m_scanResolution = 0;
    ++m_scanRevision;
    m_scanPoseKnown = false;
    m_scanSaved = false;
    emit scanChanged();
    emit scanPoseChanged();
}

QString RobotControl::saveScan(const QString &name)
{
    static const QRegularExpression mapName(QStringLiteral("^[A-Za-z0-9_-]{1,40}$"));
    if (!mapName.match(name).hasMatch())
    {
        return QStringLiteral("scan_name_invalid");
    }
    if (m_maps.contains(name))
    {
        return QStringLiteral("scan_name_used");
    }
    if (!canSaveScan())
    {
        return QStringLiteral("scan_not_ready");
    }
    if (send({{QStringLiteral("cmd"), QStringLiteral("save_map")}, {QStringLiteral("name"), name}}))
    {
        m_save.map = name;
        m_save.sentAt = QDateTime::currentSecsSinceEpoch();
        setResult(m_service->t(QStringLiteral("scan_saving")), true);
        emit stateChanged();
    }
    return QString();
}

void RobotControl::deleteMap(const QString &name)
{
    if (canDelete(name) && send({{QStringLiteral("cmd"), QStringLiteral("delete_map")}, {QStringLiteral("map"), name}}))
    {
        m_delete.map = name;
        m_delete.sentAt = QDateTime::currentSecsSinceEpoch();
    }
}

void RobotControl::clearResult() { setResult(QString(), true); }

bool RobotControl::send(const QJsonObject &command)
{
    if (!m_service->sendCommand(command))
    {
        setResult(m_service->t(QStringLiteral("nav_mqtt_connect_failed_message")), false);
        return false;
    }
    setResult(QString(), true);
    m_waiting.start();
    emit stateChanged();
    return true;
}

void RobotControl::readState()
{
    const QJsonObject previous = m_state;
    m_state = m_service->robotState();
    const auto changed = [&](const char *field) {
        return previous.value(QLatin1String(field)) != m_state.value(QLatin1String(field));
    };
    if (changed("state") || changed("mode") || changed("message") || changed("saving"))
    {
        m_waiting.stop();
    }

    // The offline message has no list.
    if (m_state.contains(QStringLiteral("maps")))
    {
        m_maps.clear();
        const QJsonArray maps = m_state.value(QStringLiteral("maps")).toArray();
        for (const QJsonValue &map : maps)
        {
            m_maps.append(map.toString());
        }
    }

    const QJsonObject saved = takeAnswer(&m_save, QStringLiteral("save_result"));
    if (!saved.isEmpty())
    {
        m_waiting.stop();
        const bool ok = saved.value(QStringLiteral("ok")).toBool();
        m_scanSaved = m_scanSaved || ok;
        setResult(ok ? m_service->t(QStringLiteral("scan_saved"))
                           .replace(QStringLiteral("{map}"), saved.value(QStringLiteral("name")).toString())
                     : saved.value(QStringLiteral("message")).toString(), ok);
    }

    const QJsonObject deleted = takeAnswer(&m_delete, QStringLiteral("delete_result"));
    if (!deleted.isEmpty())
    {
        m_waiting.stop();
        const bool ok = deleted.value(QStringLiteral("ok")).toBool();
        const QString name = deleted.value(QStringLiteral("name")).toString();
        if (ok)
        {
            // Keep the points of this device too, out of the way of a new map with this name.
            const QString points = RobotMap::editedPointsPath(name);
            if (!points.isEmpty() && QFile::exists(points))
            {
                const QString folder = QFileInfo(points).path() + QStringLiteral("/deleted");
                QDir().mkpath(folder);
                QFile::rename(points, QStringLiteral("%1/%2_%3_config_wp.json").arg(folder, name)
                                          .arg(QDateTime::currentSecsSinceEpoch()));
            }
            m_service->forgetMap(name);
        }
        setResult(ok ? m_service->t(QStringLiteral("map_deleted")).replace(QStringLiteral("{map}"), name)
                     : deleted.value(QStringLiteral("message")).toString(), ok);
    }
    emit stateChanged();
}

// The state is retained and the Admin GUI can send commands too, so take only the answer to our request.
QJsonObject RobotControl::takeAnswer(Request *request, const QString &field) const
{
    const QJsonObject answer = m_state.value(field).toObject();
    if (request->map.isEmpty() || answer.value(QStringLiteral("name")).toString() != request->map
        || answer.value(QStringLiteral("stamp")).toDouble() < request->sentAt - ClockDifferenceSeconds)
    {
        return {};
    }
    request->map.clear();
    return answer;
}

void RobotControl::readScan(const QJsonObject &message)
{
    const QImage image = QImage::fromData(
        QByteArray::fromBase64(message.value(QStringLiteral("png")).toString().toLatin1()));
    const double resolution = message.value(QStringLiteral("resolution")).toDouble();
    if (image.isNull() || resolution <= 0)
    {
        return;
    }
    m_scan = image;
    ++m_scanRevision;
    m_scanResolution = resolution;
    m_scanOrigin = QPointF(message.value(QStringLiteral("origin_x")).toDouble(),
                           message.value(QStringLiteral("origin_y")).toDouble());
    emit scanChanged();
    emit scanPoseChanged();
}

void RobotControl::readScanPose(const QJsonObject &message)
{
    m_scanPoseKnown = true;
    m_scanPose = QPointF(message.value(QStringLiteral("x")).toDouble(), message.value(QStringLiteral("y")).toDouble());
    m_scanHeading = message.value(QStringLiteral("theta")).toDouble();
    emit scanPoseChanged();
}

void RobotControl::setResult(const QString &text, bool ok)
{
    m_result = text;
    m_resultOk = ok;
    emit resultChanged();
}
