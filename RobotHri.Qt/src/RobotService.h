#pragma once

#include "RobotMap.h"
#include "TripLog.h"

#include <QObject>
#include <QByteArray>
#include <QElapsedTimer>
#include <QImage>
#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#ifdef ROBOT_HRI_HAS_QT_MQTT
class QMqttClient;
#endif
class GeminiQnaService;
class QTimer;
class SpeechReviewController;
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
class LaptopSpeechRecognizer;
#endif
#ifdef ROBOT_HRI_HAS_TTS
class QTextToSpeech;
#endif
#ifdef ROBOT_HRI_HAS_VOSK
class VoskSpeechRecognizer;
#endif

class RobotService final : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(int languageRevision READ languageRevision NOTIFY languageChanged)
    Q_PROPERTY(QString welcomeText READ welcomeText NOTIFY languageChanged)
    Q_PROPERTY(QVariantList rooms READ rooms NOTIFY mapChanged)
    Q_PROPERTY(QString navigationMessage READ navigationMessage NOTIFY navigationMessageChanged)
    Q_PROPERTY(QString activeRoomKey READ activeRoomKey NOTIFY activeRoomKeyChanged)
    Q_PROPERTY(bool navigating READ navigating NOTIFY navigatingChanged)
    Q_PROPERTY(QString deliveryMessage READ deliveryMessage NOTIFY deliveryMessageChanged)
    Q_PROPERTY(QString qnaPrompt READ qnaPrompt NOTIFY qnaPromptChanged)
    Q_PROPERTY(bool qnaBusy READ qnaBusy NOTIFY qnaBusyChanged)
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
    Q_PROPERTY(QString batteryText READ batteryText NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotMapX READ robotMapX NOTIFY robotStatusChanged)
    Q_PROPERTY(double robotMapY READ robotMapY NOTIFY robotStatusChanged)
    Q_PROPERTY(int mapPixelWidth READ mapPixelWidth NOTIFY mapChanged)
    Q_PROPERTY(int mapPixelHeight READ mapPixelHeight NOTIFY mapChanged)
    Q_PROPERTY(bool soundEnabled READ soundEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int soundVolume READ soundVolume NOTIFY settingsChanged)
    Q_PROPERTY(double navigationSpeed READ navigationSpeed NOTIFY settingsChanged)

public:
    explicit RobotService(QObject *parent = nullptr);

    QString page() const;
    void setPage(const QString &page);
    QString language() const;
    int languageRevision() const;
    QString welcomeText() const;
    QVariantList rooms() const;
    QString navigationMessage() const;
    QString activeRoomKey() const;
    bool navigating() const;
    QString deliveryMessage() const;
    QString qnaPrompt() const;
    bool qnaBusy() const;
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
    QString batteryText() const;
    double robotMapX() const;
    double robotMapY() const;
    int mapPixelWidth() const;
    int mapPixelHeight() const;
    bool robotLocated() const;
    QString mapName() const;
    double robotX() const;
    double robotY() const;
    double robotHeading() const;
    bool velocityKnown() const;
    // True until the robot has stood still for a while.
    bool robotMoving() const;
    double leftVelocity() const;
    double rightVelocity() const;
    bool isConnected() const;
    // Map pixels, for the map on the navigation page.
    QVariantList mapPoints() const;
    QVariantList plannedPath() const;
    QVariantList travelledPath() const;
    // Newest first; see TripLog.
    QVariantList tripReports() const;
    QString mapImageId() const;
    QImage mapImage() const;
    // The map to show while the robot is not navigating with another one.
    void pickMap(const QString &name);
    QString pickedMap() const;
    // The map the robot navigates with, or else the picked one. The shown map follows it.
    QString wantedMap() const;
    const RobotMap &map() const;
    void reloadPoints();
    void forgetMap(const QString &name);
    // The last robot/state message.
    QJsonObject robotState() const;
    bool sendCommand(const QJsonObject &command);
    bool manualDrive() const;
    void setManualDrive(bool manual);
    // Degrees the robot was told to turn after it reached Home, or -1.
    int homeAngle() const;
    bool soundEnabled() const;
    int soundVolume() const;
    double navigationSpeed() const;

    Q_INVOKABLE QString t(const QString &key) const;
    Q_INVOKABLE QString roomKeyAt(int index) const;
    Q_INVOKABLE void toggleLanguage();
    Q_INVOKABLE bool selectRoom(const QString &roomKey);
    Q_INVOKABLE void cancelNavigation();
    Q_INVOKABLE bool startDelivery(const QString &roomKey,
                                   const QString &item,
                                   const QString &sender,
                                   const QString &receiver,
                                   const QString &note);
    Q_INVOKABLE void finishDelivery();
    Q_INVOKABLE void askQuestion(const QString &question);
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
    Q_INVOKABLE void speakQnaAnswer();
    Q_INVOKABLE void speakText(const QString &text);
    Q_INVOKABLE QVariantMap loadSetupDraft() const;
    Q_INVOKABLE void saveSetupDraft(const QVariantMap &values);
    Q_INVOKABLE void setSoundEnabled(bool enabled);
    Q_INVOKABLE void setSoundVolume(int volume);
    Q_INVOKABLE void setNavigationSpeed(double speed);

signals:
    void pageChanged();
    void languageChanged();
    void navigationMessageChanged();
    void activeRoomKeyChanged();
    void navigatingChanged();
    void deliveryMessageChanged();
    void qnaPromptChanged();
    void qnaBusyChanged();
    void qnaResultChanged();
    void listeningChanged();
    void speechCancellableChanged();
    void speechTranscriptChanged();
    void speechReviewChanged();
    void speechQuestionConfirmed(const QString &question);
    void robotStatusChanged();
    void connectionChanged();
    void plannedPathChanged();
    void travelledPathChanged();
    void tripReportsChanged();
    void mapChanged();
    void robotStateChanged();
    void scanMapReceived(const QJsonObject &message);
    void scanPoseReceived(const QJsonObject &message);
    void manualDriveChanged();
    void homeAngleChanged();
    void settingsChanged();

private:
    void loadTranslations();
    void beginSpeechReview(const QString &text);
    void updateQnaBusy();
    void clearQnaResult();
    void sendQnaRequest(const QString &question, const QString &language);
    void maintainConnection();
    void publish(const char *topic, const QByteArray &payload, quint8 qos = 0);
    void updateShownMap();
    void updateRooms();
    void setHomeAngle(int angle);
    void turnAtHome();
    void finishTrip(bool arrived);
    void setMap(const RobotMap &map);
    void clearPaths();
    void recordTravelledPath();
    void setNavigationMessage(const QString &message);
    void speak(const QString &text);
    void processMqttMessage(const QByteArray &message, const QString &topic);

    QString m_page = QStringLiteral("main");
    QString m_language;
    int m_languageRevision = 0;
    QJsonObject m_translations;
    QVariantList m_rooms;
    QString m_navigationMessage;
    QString m_activeRoomKey;
    bool m_navigating = false;
    QString m_deliveryMessage;
    QString m_qnaPrompt;
    bool m_qnaBusy = false;
    bool m_qnaRequestActive = false;
    quint64 m_qnaGeneration = 0;
    QString m_qnaAnswer;
    QString m_qnaError;
    QString m_lastQnaQuestion;
    QString m_lastQnaLanguage;
    double m_batteryPercent = -1;
    QPointF m_robotPosition;
    double m_robotHeading = 0; // degrees, map frame
    bool m_velocityKnown = false;
    double m_leftVelocity = 0;
    double m_rightVelocity = 0;
    QVariantList m_plannedPath;
    QVariantList m_travelledPath;
    QPointF m_restPosition;
    QElapsedTimer m_movedAge; // since the robot last moved
    QElapsedTimer m_locationAge; // invalid until the robot reports its position on this map
    QJsonObject m_robotState;
    QJsonObject m_lastOnlineState;
    bool m_manualDrive = false;
    int m_homeAngle = -1; // shown on the navigation page
    QByteArray m_homeTurn; // sent to the robot
    QTimer *m_homeTurnTimer = nullptr;
    TripLog m_tripLog;
    QVariantList m_tripReports;
    QString m_pickedMap = QStringLiteral("b1_lab_map");
    RobotMap m_map;
    RobotMap m_receivedMap;
    int m_mapRevision = 0;
    QElapsedTimer m_mapRequestAge;
    QString m_requestedMap;
    bool m_soundEnabled = true;
    int m_soundVolume = 100;
    double m_navigationSpeed = 1.0;
    GeminiQnaService *m_qna = nullptr;
    SpeechReviewController *m_speechReview = nullptr;
    bool m_acceptSpeechTranscript = false;
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    LaptopSpeechRecognizer *m_laptopSpeech = nullptr;
#endif

#ifdef ROBOT_HRI_HAS_QT_MQTT
    QMqttClient *m_mqtt = nullptr;
#endif
#ifdef ROBOT_HRI_HAS_TTS
    QTextToSpeech *m_tts = nullptr;
#endif
#ifdef ROBOT_HRI_HAS_VOSK
    VoskSpeechRecognizer *m_vosk = nullptr;
#endif
};
