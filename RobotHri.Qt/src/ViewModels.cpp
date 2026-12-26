#include "ViewModels.h"

#include "RobotService.h"

#include <QCryptographicHash>
#include <QGuiApplication>
#include <QInputMethod>
#include <QInputMethodEvent>
#include <QQuickItem>
#include <QSettings>
#include <QUuid>
#include <QtGlobal>
#include <algorithm>

namespace
{
QVariantMap labDevice(const QString &key, const QString &image, const QString &titleKey,
                      const QString &subtitle, const QString &descriptionKey)
{
    return {{QStringLiteral("key"), key}, {QStringLiteral("image"), image},
            {QStringLiteral("titleKey"), titleKey}, {QStringLiteral("subtitle"), subtitle},
            {QStringLiteral("descriptionKey"), descriptionKey}};
}

QByteArray passwordHash(const QString &password, const QByteArray &salt)
{
    // Many rounds, so that guessing a short password from the stored hash takes long.
    QByteArray hash = salt + password.toUtf8();
    for (int i = 0; i < 50000; ++i)
    {
        hash = QCryptographicHash::hash(salt + hash, QCryptographicHash::Sha256);
    }
    return hash.toHex();
}
}

AppViewModel::AppViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(m_service, &RobotService::pageChanged, this, &AppViewModel::pageChanged);
    connect(m_service, &RobotService::languageChanged, this, &AppViewModel::languageChanged);
    connect(m_service, &RobotService::robotStatusChanged, this, &AppViewModel::robotStatusChanged);
    connect(m_service, &RobotService::mapChanged, this, &AppViewModel::mapChanged);
    connect(m_service, &RobotService::connectionChanged, this, &AppViewModel::connectionChanged);
}

QString AppViewModel::page() const { return m_service->page(); }
void AppViewModel::setPage(const QString &page) { m_service->setPage(page); }
QString AppViewModel::language() const { return m_service->language(); }
int AppViewModel::languageRevision() const { return m_service->languageRevision(); }
QString AppViewModel::welcomeText() const { return m_service->welcomeText(); }
QString AppViewModel::batteryText() const { return m_service->batteryText(); }
double AppViewModel::robotMapX() const { return m_service->robotMapX(); }
double AppViewModel::robotMapY() const { return m_service->robotMapY(); }
int AppViewModel::mapPixelWidth() const { return m_service->mapPixelWidth(); }
int AppViewModel::mapPixelHeight() const { return m_service->mapPixelHeight(); }
bool AppViewModel::robotLocated() const { return m_service->robotLocated(); }
QString AppViewModel::mapImageId() const { return m_service->mapImageId(); }
QString AppViewModel::mapName() const { return m_service->mapName(); }
double AppViewModel::robotX() const { return m_service->robotX(); }
double AppViewModel::robotY() const { return m_service->robotY(); }
double AppViewModel::robotHeading() const { return m_service->robotHeading(); }
bool AppViewModel::velocityKnown() const { return m_service->velocityKnown(); }
double AppViewModel::leftVelocity() const { return m_service->leftVelocity(); }
double AppViewModel::rightVelocity() const { return m_service->rightVelocity(); }
bool AppViewModel::connected() const { return m_service->isConnected(); }
QString AppViewModel::t(const QString &key) const { return m_service->t(key); }
void AppViewModel::toggleLanguage() { m_service->toggleLanguage(); }
void AppViewModel::navigate(const QString &page) { setPage(page); }
bool AppViewModel::robotMoving() const { return m_service->robotMoving(); }

void AppViewModel::allowInputMethod(QObject *field, bool allowed) const
{
    if (auto *item = qobject_cast<QQuickItem *>(field))
    {
        item->setFlag(QQuickItem::ItemAcceptsInputMethod, allowed);
    }
}

void AppViewModel::finishTyping() const
{
    QObject *field = QGuiApplication::focusObject();
    if (field == nullptr || field->property("preeditText").toString().isEmpty())
    {
        return;
    }

    const QString composed = field->property("preeditText").toString();
    const QString text = field->property("text").toString();
    // Some input methods hand over the letters here, others (Windows) ignore commit() or drop them.
    QGuiApplication::inputMethod()->commit();
    QGuiApplication::inputMethod()->reset();
    if (field->property("text").toString() == text)
    {
        QInputMethodEvent event;
        event.setCommitString(composed);
        QCoreApplication::sendEvent(field, &event);
    }
}

QnaViewModel::QnaViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(m_service, &RobotService::qnaPromptChanged, this, &QnaViewModel::promptChanged);
    connect(m_service, &RobotService::qnaBusyChanged, this, &QnaViewModel::busyChanged);
    connect(m_service, &RobotService::qnaResultChanged, this, &QnaViewModel::qnaResultChanged);
    connect(m_service, &RobotService::listeningChanged, this, &QnaViewModel::listeningChanged);
    connect(m_service, &RobotService::speechCancellableChanged, this, &QnaViewModel::speechCancellableChanged);
    connect(m_service, &RobotService::speechTranscriptChanged, this, &QnaViewModel::speechTranscriptChanged);
    connect(m_service, &RobotService::speechReviewChanged, this, &QnaViewModel::speechReviewChanged);
}

QString QnaViewModel::prompt() const { return m_service->qnaPrompt(); }
bool QnaViewModel::busy() const { return m_service->qnaBusy(); }
QString QnaViewModel::qnaAnswer() const { return m_service->qnaAnswer(); }
QString QnaViewModel::qnaError() const { return m_service->qnaError(); }
bool QnaViewModel::qnaRequestActive() const { return m_service->qnaRequestActive(); }
bool QnaViewModel::listening() const { return m_service->listening(); }
bool QnaViewModel::speechCancellable() const { return m_service->speechCancellable(); }
QString QnaViewModel::speechTranscript() const { return m_service->speechTranscript(); }
bool QnaViewModel::speechReviewActive() const { return m_service->speechReviewActive(); }
int QnaViewModel::speechReviewSeconds() const { return m_service->speechReviewSeconds(); }
bool QnaViewModel::speechReviewPaused() const { return m_service->speechReviewPaused(); }
QString QnaViewModel::speechConfirmedQuestion() const { return m_service->speechConfirmedQuestion(); }
void QnaViewModel::ask(const QString &question) { m_service->askQuestion(question); }
void QnaViewModel::cancelQnaRequest() { m_service->cancelQnaRequest(); }
void QnaViewModel::retryQnaRequest() { m_service->retryQnaRequest(); }
void QnaViewModel::toggleListening() { m_service->toggleListening(); }
void QnaViewModel::cancelSpeech() { m_service->cancelSpeech(); }
void QnaViewModel::setSpeechTranscript(const QString &text) { m_service->setSpeechTranscript(text); }
void QnaViewModel::noteSpeechReviewActivity() { m_service->noteSpeechReviewActivity(); }
void QnaViewModel::setSpeechReviewPaused(bool paused) { m_service->setSpeechReviewPaused(paused); }
void QnaViewModel::confirmSpeechReview() { m_service->confirmSpeechReview(); }
void QnaViewModel::cancelSpeechReview() { m_service->cancelSpeechReview(); }
void QnaViewModel::rerecordSpeech() { m_service->rerecordSpeech(); }
void QnaViewModel::speakAnswer() { m_service->speakQnaAnswer(); }

NavigationViewModel::NavigationViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(m_service, &RobotService::mapChanged, this, &NavigationViewModel::roomsChanged);
    connect(m_service, &RobotService::navigationMessageChanged, this, &NavigationViewModel::messageChanged);
    connect(m_service, &RobotService::activeRoomKeyChanged, this, &NavigationViewModel::activeRoomKeyChanged);
    connect(m_service, &RobotService::navigatingChanged, this, &NavigationViewModel::navigatingChanged);
    connect(m_service, &RobotService::mapChanged, this, &NavigationViewModel::mapPointsChanged);
    connect(m_service, &RobotService::plannedPathChanged, this, &NavigationViewModel::plannedPathChanged);
    connect(m_service, &RobotService::travelledPathChanged, this, &NavigationViewModel::travelledPathChanged);
    connect(m_service, &RobotService::tripReportsChanged, this, &NavigationViewModel::tripReportsChanged);
}

QVariantList NavigationViewModel::rooms() const { return m_service->rooms(); }
QString NavigationViewModel::message() const { return m_service->navigationMessage(); }
QString NavigationViewModel::activeRoomKey() const { return m_service->activeRoomKey(); }
bool NavigationViewModel::navigating() const { return m_service->navigating(); }
QVariantList NavigationViewModel::mapPoints() const { return m_service->mapPoints(); }
QVariantList NavigationViewModel::plannedPath() const { return m_service->plannedPath(); }
QVariantList NavigationViewModel::travelledPath() const { return m_service->travelledPath(); }
QVariantList NavigationViewModel::tripReports() const { return m_service->tripReports(); }
QVariantMap NavigationViewModel::tripSamples(const QVariantMap &report) const { return TripLog::readSamples(report); }
QVariantMap NavigationViewModel::tripJourney(const QVariantMap &report) const { return TripLog::readJourney(report); }
void NavigationViewModel::selectRoom(const QString &roomKey) { m_service->selectRoom(roomKey); }
void NavigationViewModel::cancel() { m_service->cancelNavigation(); }

DeliveryViewModel::DeliveryViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(m_service, &RobotService::deliveryMessageChanged, this, &DeliveryViewModel::messageChanged);
}

QString DeliveryViewModel::message() const { return m_service->deliveryMessage(); }
bool DeliveryViewModel::delivering() const { return m_delivering; }
QString DeliveryViewModel::roomKeyAt(int index) const { return m_service->roomKeyAt(index); }
void DeliveryViewModel::start(const QString &roomKey, const QString &item, const QString &sender,
                              const QString &receiver, const QString &note)
{
    const bool started = m_service->startDelivery(roomKey, item, sender, receiver, note);
    if (m_delivering != started)
    {
        m_delivering = started;
        emit deliveringChanged();
    }
}
void DeliveryViewModel::finish()
{
    m_service->finishDelivery();
    if (m_delivering)
    {
        m_delivering = false;
        emit deliveringChanged();
    }
}

LabViewModel::LabViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    m_devices = {
        labDevice(QStringLiteral("ifm"), QStringLiteral("lab_ifm.png"), QStringLiteral("lab_about_ifm"), QStringLiteral("IO-Link · PROFINET · PLC"), QStringLiteral("lab_device_ifm")),
        labDevice(QStringLiteral("plc"), QStringLiteral("lab_plc.png"), QStringLiteral("lab_about_plc"), QStringLiteral("Siemens S7 · Automation"), QStringLiteral("lab_device_plc")),
        labDevice(QStringLiteral("step"), QStringLiteral("lab_step.png"), QStringLiteral("lab_about_step"), QStringLiteral("TB6600 · Lead Screw · Encoder"), QStringLiteral("lab_device_step")),
        labDevice(QStringLiteral("hmi"), QStringLiteral("lab_hmi.png"), QStringLiteral("lab_about_hmi"), QStringLiteral("Touchscreen · SCADA · Alarms"), QStringLiteral("lab_device_hmi"))
    };
}

QVariantList LabViewModel::devices() const { return m_devices; }
QString LabViewModel::selectedDeviceKey() const { return m_selectedDeviceKey; }
QVariantMap LabViewModel::selectedDevice() const
{
    for (const QVariant &value : m_devices)
    {
        const QVariantMap device = value.toMap();
        if (device.value(QStringLiteral("key")).toString() == m_selectedDeviceKey)
        {
            return device;
        }
    }
    return {};
}
bool LabViewModel::showingDetail() const { return !m_selectedDeviceKey.isEmpty(); }
void LabViewModel::selectDevice(const QString &key)
{
    const bool exists = std::any_of(m_devices.cbegin(), m_devices.cend(), [&key](const QVariant &value) {
        return value.toMap().value(QStringLiteral("key")).toString() == key;
    });
    if (!exists || m_selectedDeviceKey == key) return;
    m_selectedDeviceKey = key;
    emit selectedDeviceChanged();
}
void LabViewModel::clearSelection()
{
    if (m_selectedDeviceKey.isEmpty()) return;
    m_selectedDeviceKey.clear();
    emit selectedDeviceChanged();
}
void LabViewModel::speak(const QString &text) { m_service->speakText(text); }

SetupViewModel::SetupViewModel(RobotService *service, QObject *parent)
    : QObject(parent), m_service(service)
{
    load();
    connect(m_service, &RobotService::settingsChanged, this, &SetupViewModel::navigationSpeedChanged);
}

QString SetupViewModel::basicMode() const { return m_basicMode; }
bool SetupViewModel::soundOn() const { return m_soundOn; }
int SetupViewModel::musicVolume() const { return m_musicVolume; }
int SetupViewModel::speechVolume() const { return m_speechVolume; }
int SetupViewModel::obstacleVolume() const { return m_obstacleVolume; }
int SetupViewModel::timeTab() const { return m_timeTab; }
double SetupViewModel::routeWaitTime() const { return m_routeWaitTime; }
double SetupViewModel::deliveryWaitTime() const { return m_deliveryWaitTime; }
double SetupViewModel::roughTerrainSpeed() const { return m_roughTerrainSpeed; }
double SetupViewModel::rotationSpeed() const { return m_rotationSpeed; }
bool SetupViewModel::weightLimitEnabled() const { return m_weightLimitEnabled; }
bool SetupViewModel::voiceCountdownEnabled() const { return m_voiceCountdownEnabled; }
bool SetupViewModel::mapB1Selected() const { return m_mapB1Selected; }
bool SetupViewModel::adminMode() const { return m_adminMode; }
double SetupViewModel::navigationSpeed() const { return m_service->navigationSpeed(); }

void SetupViewModel::setBasicMode(const QString &value) { if (m_basicMode == value) return; m_basicMode = value; emit basicModeChanged(); }
void SetupViewModel::setSoundOn(bool value) { if (m_soundOn == value) return; m_soundOn = value; m_service->setSoundEnabled(value); emit soundOnChanged(); }
void SetupViewModel::setMusicVolume(int value) { value = qBound(0, value, 100); if (m_musicVolume == value) return; m_musicVolume = value; emit musicVolumeChanged(); }
void SetupViewModel::setSpeechVolume(int value) { value = qBound(0, value, 100); if (m_speechVolume == value) return; m_speechVolume = value; m_service->setSoundVolume(value); emit speechVolumeChanged(); }
void SetupViewModel::setObstacleVolume(int value) { value = qBound(0, value, 100); if (m_obstacleVolume == value) return; m_obstacleVolume = value; emit obstacleVolumeChanged(); }
void SetupViewModel::setTimeTab(int value) { value = qBound(0, value, 2); if (m_timeTab == value) return; m_timeTab = value; emit timeTabChanged(); }
void SetupViewModel::setRouteWaitTime(double value) { if (qFuzzyCompare(m_routeWaitTime, value)) return; m_routeWaitTime = value; emit routeWaitTimeChanged(); }
void SetupViewModel::setDeliveryWaitTime(double value) { if (qFuzzyCompare(m_deliveryWaitTime, value)) return; m_deliveryWaitTime = value; emit deliveryWaitTimeChanged(); }
void SetupViewModel::setRoughTerrainSpeed(double value) { if (qFuzzyCompare(m_roughTerrainSpeed, value)) return; m_roughTerrainSpeed = value; emit roughTerrainSpeedChanged(); }
void SetupViewModel::setRotationSpeed(double value) { if (qFuzzyCompare(m_rotationSpeed, value)) return; m_rotationSpeed = value; emit rotationSpeedChanged(); }
void SetupViewModel::setWeightLimitEnabled(bool value) { if (m_weightLimitEnabled == value) return; m_weightLimitEnabled = value; emit weightLimitEnabledChanged(); }
void SetupViewModel::setVoiceCountdownEnabled(bool value) { if (m_voiceCountdownEnabled == value) return; m_voiceCountdownEnabled = value; emit voiceCountdownEnabledChanged(); }
void SetupViewModel::setMapB1Selected(bool value) { const bool changed = m_mapB1Selected != value; m_mapB1Selected = value; pickMap(); if (changed) emit mapB1SelectedChanged(); }
void SetupViewModel::setAdminMode(bool value) { if (m_adminMode == value) return; m_adminMode = value; emit adminModeChanged(); }
void SetupViewModel::setNavigationSpeed(double value) { m_service->setNavigationSpeed(value); }

bool SetupViewModel::hasPassword() const { return QSettings().contains(QStringLiteral("setupPassword/hash")); }

bool SetupViewModel::checkPassword(const QString &password) const
{
    const QSettings settings;
    return hasPassword()
        && settings.value(QStringLiteral("setupPassword/hash")).toByteArray()
            == passwordHash(password, settings.value(QStringLiteral("setupPassword/salt")).toByteArray());
}

void SetupViewModel::setPassword(const QString &password)
{
    const QByteArray salt = QUuid::createUuid().toByteArray();
    QSettings settings;
    settings.setValue(QStringLiteral("setupPassword/salt"), salt);
    settings.setValue(QStringLiteral("setupPassword/hash"), passwordHash(password, salt));
    settings.sync();
}

void SetupViewModel::load()
{
    const QVariantMap saved = m_service->loadSetupDraft();
    m_basicMode = saved.value(QStringLiteral("basicMode"), QStringLiteral("multi")).toString();
    m_soundOn = saved.value(QStringLiteral("soundOn"), m_service->soundEnabled()).toBool();
    m_musicVolume = saved.value(QStringLiteral("musicVolume"), 100).toInt();
    m_speechVolume = saved.value(QStringLiteral("speechVolume"), m_service->soundVolume()).toInt();
    m_obstacleVolume = saved.value(QStringLiteral("obstacleVolume"), 100).toInt();
    m_timeTab = saved.value(QStringLiteral("timeTab"), 0).toInt();
    m_routeWaitTime = saved.value(QStringLiteral("routeWaitTime"), 120).toDouble();
    m_deliveryWaitTime = saved.value(QStringLiteral("deliveryWaitTime"), 107).toDouble();
    m_roughTerrainSpeed = saved.value(QStringLiteral("roughTerrainSpeed"), 1.0).toDouble();
    m_rotationSpeed = saved.value(QStringLiteral("rotationSpeed"), 1.2).toDouble();
    m_weightLimitEnabled = saved.value(QStringLiteral("weightLimitEnabled"), false).toBool();
    m_voiceCountdownEnabled = saved.value(QStringLiteral("voiceCountdownEnabled"), false).toBool();
    m_mapB1Selected = saved.value(QStringLiteral("mapB1Selected"), true).toBool();
    pickMap();
}

void SetupViewModel::pickMap()
{
    m_service->pickMap(m_mapB1Selected ? QStringLiteral("b1_lab_map") : QStringLiteral("B2_map"));
}

void SetupViewModel::save()
{
    m_service->saveSetupDraft({
        {QStringLiteral("basicMode"), m_basicMode}, {QStringLiteral("soundOn"), m_soundOn},
        {QStringLiteral("musicVolume"), m_musicVolume}, {QStringLiteral("speechVolume"), m_speechVolume},
        {QStringLiteral("obstacleVolume"), m_obstacleVolume}, {QStringLiteral("timeTab"), m_timeTab},
        {QStringLiteral("routeWaitTime"), m_routeWaitTime}, {QStringLiteral("deliveryWaitTime"), m_deliveryWaitTime},
        {QStringLiteral("roughTerrainSpeed"), m_roughTerrainSpeed}, {QStringLiteral("rotationSpeed"), m_rotationSpeed},
        {QStringLiteral("weightLimitEnabled"), m_weightLimitEnabled}, {QStringLiteral("voiceCountdownEnabled"), m_voiceCountdownEnabled},
        {QStringLiteral("mapB1Selected"), m_mapB1Selected}
    });
}
