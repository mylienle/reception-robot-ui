#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class RobotService;

class AppViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(int languageRevision READ languageRevision NOTIFY languageChanged)
    Q_PROPERTY(QString welcomeText READ welcomeText NOTIFY languageChanged)
    Q_PROPERTY(QString batteryText READ batteryText NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotMapX READ robotMapX NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotMapY READ robotMapY NOTIFY robotStatusChanged)
    Q_PROPERTY(int mapPixelWidth READ mapPixelWidth NOTIFY mapChanged)
    Q_PROPERTY(int mapPixelHeight READ mapPixelHeight NOTIFY mapChanged)
    Q_PROPERTY(bool robotLocated READ robotLocated NOTIFY robotStatusChanged)
    Q_PROPERTY(QString mapImageId READ mapImageId NOTIFY mapChanged)
    Q_PROPERTY(QString mapName READ mapName NOTIFY mapChanged)
    Q_PROPERTY(double robotX READ robotX NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotY READ robotY NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotHeading READ robotHeading NOTIFY robotStatusChanged)
    Q_PROPERTY(bool velocityKnown READ velocityKnown NOTIFY robotStatusChanged)
    Q_PROPERTY(double leftVelocity READ leftVelocity NOTIFY robotStatusChanged)
    Q_PROPERTY(double rightVelocity READ rightVelocity NOTIFY robotStatusChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)

public:
    explicit AppViewModel(RobotService *service, QObject *parent = nullptr);

    QString page() const;
    void setPage(const QString &page);
    QString language() const;
    int languageRevision() const;
    QString welcomeText() const;
    QString batteryText() const;
    double robotMapX() const;
    double robotMapY() const;
    int mapPixelWidth() const;
    int mapPixelHeight() const;
    bool robotLocated() const;
    QString mapImageId() const;
    QString mapName() const;
    double robotX() const;
    double robotY() const;
    double robotHeading() const;
    bool velocityKnown() const;
    double leftVelocity() const;
    double rightVelocity() const;
    bool connected() const;

    Q_INVOKABLE QString t(const QString &key) const;
    Q_INVOKABLE void toggleLanguage();
    Q_INVOKABLE void navigate(const QString &page);
    Q_INVOKABLE bool robotMoving() const;
    // An input method (Vietnamese typing) shows its letters unmasked and keeps them out of the text.
    Q_INVOKABLE void allowInputMethod(QObject *field, bool allowed) const;
    // Puts the letters that are still being composed into the text; call it before reading a field.
    Q_INVOKABLE void finishTyping() const;

signals:
    void pageChanged();
    void languageChanged();
    void robotStatusChanged();
    void mapChanged();
    void connectionChanged();

private:
    RobotService *m_service;
};

class QnaViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString prompt READ prompt NOTIFY promptChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString qnaAnswer READ qnaAnswer NOTIFY qnaResultChanged)
    Q_PROPERTY(QString qnaError READ qnaError NOTIFY qnaResultChanged)
    Q_PROPERTY(bool qnaRequestActive READ qnaRequestActive NOTIFY qnaResultChanged)
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)
    Q_PROPERTY(bool speechCancellable READ speechCancellable NOTIFY speechCancellableChanged)
    Q_PROPERTY(QString speechTranscript READ speechTranscript NOTIFY speechTranscriptChanged)
    Q_PROPERTY(bool speechReviewActive READ speechReviewActive NOTIFY speechReviewChanged)
    Q_PROPERTY(int speechReviewSeconds READ speechReviewSeconds NOTIFY speechReviewChanged)
    Q_PROPERTY(bool speechReviewPaused READ speechReviewPaused NOTIFY speechReviewChanged)
    Q_PROPERTY(QString speechConfirmedQuestion READ speechConfirmedQuestion NOTIFY speechReviewChanged)

public:
    explicit QnaViewModel(RobotService *service, QObject *parent = nullptr);

    QString prompt() const;
    bool busy() const;
    QString qnaAnswer() const;
    QString qnaError() const;
    bool qnaRequestActive() const;
    bool listening() const;
    bool speechCancellable() const;
    QString speechTranscript() const;
    bool speechReviewActive() const;
    int speechReviewSeconds() const;
    bool speechReviewPaused() const;
    QString speechConfirmedQuestion() const;

    Q_INVOKABLE void ask(const QString &question);
    Q_INVOKABLE void cancelQnaRequest();
    Q_INVOKABLE void retryQnaRequest();
    Q_INVOKABLE void toggleListening();
    Q_INVOKABLE void cancelSpeech();
    Q_INVOKABLE void setSpeechTranscript(const QString &text);
    Q_INVOKABLE void noteSpeechReviewActivity();
    Q_INVOKABLE void setSpeechReviewPaused(bool paused);
    Q_INVOKABLE void confirmSpeechReview();
    Q_INVOKABLE void cancelSpeechReview();
    Q_INVOKABLE void rerecordSpeech();
    Q_INVOKABLE void speakAnswer();

signals:
    void promptChanged();
    void busyChanged();
    void qnaResultChanged();
    void listeningChanged();
    void speechCancellableChanged();
    void speechTranscriptChanged();
    void speechReviewChanged();

private:
    RobotService *m_service;
};

class NavigationViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList rooms READ rooms NOTIFY roomsChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(QString activeRoomKey READ activeRoomKey NOTIFY activeRoomKeyChanged)
    Q_PROPERTY(bool navigating READ navigating NOTIFY navigatingChanged)
    Q_PROPERTY(QVariantList mapPoints READ mapPoints NOTIFY mapPointsChanged)
    Q_PROPERTY(QVariantList plannedPath READ plannedPath NOTIFY plannedPathChanged)
    Q_PROPERTY(QVariantList travelledPath READ travelledPath NOTIFY travelledPathChanged)
    Q_PROPERTY(QVariantList tripReports READ tripReports NOTIFY tripReportsChanged)

public:
    explicit NavigationViewModel(RobotService *service, QObject *parent = nullptr);

    QVariantList rooms() const;
    QString message() const;
    QString activeRoomKey() const;
    bool navigating() const;
    QVariantList mapPoints() const;
    QVariantList plannedPath() const;
    QVariantList travelledPath() const;
    QVariantList tripReports() const;
    // See TripLog::readSamples() and readJourney().
    Q_INVOKABLE QVariantMap tripSamples(const QVariantMap &report) const;
    Q_INVOKABLE QVariantMap tripJourney(const QVariantMap &report) const;

    Q_INVOKABLE void selectRoom(const QString &roomKey);
    Q_INVOKABLE void cancel();

signals:
    void roomsChanged();
    void messageChanged();
    void activeRoomKeyChanged();
    void navigatingChanged();
    void mapPointsChanged();
    void plannedPathChanged();
    void travelledPathChanged();
    void tripReportsChanged();

private:
    RobotService *m_service;
};

class DeliveryViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool delivering READ delivering NOTIFY deliveringChanged)

public:
    explicit DeliveryViewModel(RobotService *service, QObject *parent = nullptr);

    QString message() const;
    bool delivering() const;
    Q_INVOKABLE QString roomKeyAt(int index) const;
    Q_INVOKABLE void start(const QString &roomKey, const QString &item, const QString &sender,
                           const QString &receiver, const QString &note);
    Q_INVOKABLE void finish();

signals:
    void messageChanged();
    void deliveringChanged();

private:
    RobotService *m_service;
    bool m_delivering = false;
};

class LabViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList devices READ devices CONSTANT)
    Q_PROPERTY(QString selectedDeviceKey READ selectedDeviceKey NOTIFY selectedDeviceChanged)
    Q_PROPERTY(QVariantMap selectedDevice READ selectedDevice NOTIFY selectedDeviceChanged)
    Q_PROPERTY(bool showingDetail READ showingDetail NOTIFY selectedDeviceChanged)

public:
    explicit LabViewModel(RobotService *service, QObject *parent = nullptr);

    QVariantList devices() const;
    QString selectedDeviceKey() const;
    QVariantMap selectedDevice() const;
    bool showingDetail() const;

    Q_INVOKABLE void selectDevice(const QString &key);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void speak(const QString &text);

signals:
    void selectedDeviceChanged();

private:
    RobotService *m_service;
    QVariantList m_devices;
    QString m_selectedDeviceKey;
};

class SetupViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString basicMode READ basicMode WRITE setBasicMode NOTIFY basicModeChanged)
    Q_PROPERTY(bool soundOn READ soundOn WRITE setSoundOn NOTIFY soundOnChanged)
    Q_PROPERTY(int musicVolume READ musicVolume WRITE setMusicVolume NOTIFY musicVolumeChanged)
    Q_PROPERTY(int speechVolume READ speechVolume WRITE setSpeechVolume NOTIFY speechVolumeChanged)
    Q_PROPERTY(int obstacleVolume READ obstacleVolume WRITE setObstacleVolume NOTIFY obstacleVolumeChanged)
    Q_PROPERTY(int timeTab READ timeTab WRITE setTimeTab NOTIFY timeTabChanged)
    Q_PROPERTY(double routeWaitTime READ routeWaitTime WRITE setRouteWaitTime NOTIFY routeWaitTimeChanged)
    Q_PROPERTY(double deliveryWaitTime READ deliveryWaitTime WRITE setDeliveryWaitTime NOTIFY deliveryWaitTimeChanged)
    Q_PROPERTY(double roughTerrainSpeed READ roughTerrainSpeed WRITE setRoughTerrainSpeed NOTIFY roughTerrainSpeedChanged)
    Q_PROPERTY(double rotationSpeed READ rotationSpeed WRITE setRotationSpeed NOTIFY rotationSpeedChanged)
    Q_PROPERTY(bool weightLimitEnabled READ weightLimitEnabled WRITE setWeightLimitEnabled NOTIFY weightLimitEnabledChanged)
    Q_PROPERTY(bool voiceCountdownEnabled READ voiceCountdownEnabled WRITE setVoiceCountdownEnabled NOTIFY voiceCountdownEnabledChanged)
    Q_PROPERTY(bool mapB1Selected READ mapB1Selected WRITE setMapB1Selected NOTIFY mapB1SelectedChanged)
    // Off at every start. Only admins may cancel a trip or open the settings while the robot moves.
    Q_PROPERTY(bool adminMode READ adminMode WRITE setAdminMode NOTIFY adminModeChanged)
    Q_PROPERTY(double navigationSpeed READ navigationSpeed WRITE setNavigationSpeed NOTIFY navigationSpeedChanged)

public:
    explicit SetupViewModel(RobotService *service, QObject *parent = nullptr);

    QString basicMode() const;
    bool soundOn() const;
    int musicVolume() const;
    int speechVolume() const;
    int obstacleVolume() const;
    int timeTab() const;
    double routeWaitTime() const;
    double deliveryWaitTime() const;
    double roughTerrainSpeed() const;
    double rotationSpeed() const;
    bool weightLimitEnabled() const;
    bool voiceCountdownEnabled() const;
    bool mapB1Selected() const;
    bool adminMode() const;
    double navigationSpeed() const;

    void setBasicMode(const QString &value);
    void setSoundOn(bool value);
    void setMusicVolume(int value);
    void setSpeechVolume(int value);
    void setObstacleVolume(int value);
    void setTimeTab(int value);
    void setRouteWaitTime(double value);
    void setDeliveryWaitTime(double value);
    void setRoughTerrainSpeed(double value);
    void setRotationSpeed(double value);
    void setWeightLimitEnabled(bool value);
    void setVoiceCountdownEnabled(bool value);
    void setMapB1Selected(bool value);
    void setAdminMode(bool value);

    // The password that opens the settings. Only its salted hash is stored.
    Q_INVOKABLE bool hasPassword() const;
    Q_INVOKABLE bool checkPassword(const QString &password) const;
    Q_INVOKABLE void setPassword(const QString &password);
    void setNavigationSpeed(double value);

    Q_INVOKABLE void save();

signals:
    void basicModeChanged();
    void soundOnChanged();
    void musicVolumeChanged();
    void speechVolumeChanged();
    void obstacleVolumeChanged();
    void timeTabChanged();
    void routeWaitTimeChanged();
    void deliveryWaitTimeChanged();
    void roughTerrainSpeedChanged();
    void rotationSpeedChanged();
    void weightLimitEnabledChanged();
    void voiceCountdownEnabledChanged();
    void mapB1SelectedChanged();
    void adminModeChanged();
    void navigationSpeedChanged();

private:
    void load();
    void pickMap();
    RobotService *m_service;
    QString m_basicMode;
    bool m_soundOn = true;
    int m_musicVolume = 100;
    int m_speechVolume = 100;
    int m_obstacleVolume = 100;
    int m_timeTab = 0;
    double m_routeWaitTime = 120;
    double m_deliveryWaitTime = 107;
    double m_roughTerrainSpeed = 1.0;
    double m_rotationSpeed = 1.2;
    bool m_weightLimitEnabled = false;
    bool m_voiceCountdownEnabled = false;
    bool m_mapB1Selected = true;
    bool m_adminMode = false;
};
