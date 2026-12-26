#include "RobotService.h"
#include "GeminiQnaService.h"
#include "SpeechReviewController.h"
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
#include "LaptopSpeechRecognizer.h"
#endif
#ifdef ROBOT_HRI_HAS_VOSK
#include "VoskSpeechRecognizer.h"
#endif

#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QLineF>
#include <QLocale>
#include <QSettings>
#include <QTimer>
#include <QUuid>

#ifdef ROBOT_HRI_HAS_QT_MQTT
#include <QMqttClient>
#endif
#ifdef ROBOT_HRI_HAS_TTS
#include <QTextToSpeech>
#endif

#include <cmath>

namespace
{
// Broker, account and topics of RECEPTION_ADMIN_GUI (Reception_Robot_GUI/mqtt_config.py).
constexpr auto BrokerHost = "103.179.190.242";
constexpr quint16 BrokerPort = 1883;
constexpr auto BrokerUsername = "client";
constexpr auto BrokerPassword = "viam1234";
constexpr auto TopicGoal = "robot/goal";
constexpr auto TopicWaypoints = "robot/waypoints";
constexpr auto TopicArrival = "robot/arrival";
constexpr auto TopicLocation = "robot/location";
constexpr auto TopicVelocity = "robot/velocity";
constexpr auto TopicBattery = "robot/battery";
constexpr auto TopicState = "robot/state";
constexpr auto TopicMapImage = "robot/map_image";
constexpr auto TopicCommand = "robot/cmd";
constexpr auto TopicDriveMode = "robot/drive_mode"; // 1 = gamepad, 2 = automatic
constexpr auto TopicTurn = "robot/xoay";
constexpr auto TopicScanMap = "robot/scan_map";
constexpr auto TopicScanPose = "robot/scan_pose";

constexpr int ConnectionCheckMs = 5000;
constexpr int LocationTimeoutMs = 3000;
constexpr int StandstillMs = 15000;
constexpr double MovedMeters = 0.05; // the reported position of a standing robot varies a little
constexpr double MovingVelocity = 0.02;
constexpr int MapRequestIntervalMs = 10000;
constexpr int MaxRooms = 9;
constexpr double TravelledPathStep = 2.0; // map pixels
constexpr int HomeTurnRepeatMs = 5000;
}

RobotService::RobotService(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_language = settings.value(QStringLiteral("language"), QStringLiteral("vi")).toString();
    if (m_language != QStringLiteral("en"))
    {
        m_language = QStringLiteral("vi");
    }

    loadTranslations();
    m_navigationMessage = t(QStringLiteral("nav_where_to_go"));
    m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
    m_qnaPrompt = t(QStringLiteral("qna_tap_microphone"));
    m_soundEnabled = settings.value(QStringLiteral("soundEnabled"), true).toBool();
    m_soundVolume = settings.value(QStringLiteral("soundVolume"), 100).toInt();
    m_navigationSpeed = settings.value(QStringLiteral("navigationSpeed"), 1.0).toDouble();

    // The Admin GUI sends the turn at Home twice, 5 seconds apart.
    m_homeTurnTimer = new QTimer(this);
    m_homeTurnTimer->setSingleShot(true);
    connect(m_homeTurnTimer, &QTimer::timeout, this,
            [this]() { publish(TopicTurn, m_homeTurn); });

    setMap(RobotMap::bundled(m_pickedMap));
    m_tripReports = TripLog::readReports();

    m_speechReview = new SpeechReviewController(this);
    connect(m_speechReview, &SpeechReviewController::transcriptChanged,
            this, &RobotService::speechTranscriptChanged);
    connect(m_speechReview, &SpeechReviewController::changed,
            this, &RobotService::speechReviewChanged);
    connect(m_speechReview, &SpeechReviewController::questionConfirmed, this, [this](const QString &question) {
        if (m_page == QStringLiteral("qna")) emit speechQuestionConfirmed(question);
    });

#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    m_laptopSpeech = new LaptopSpeechRecognizer(this);
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::transcriptReady,
            this, &RobotService::beginSpeechReview);
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::listeningChanged,
            this, &RobotService::listeningChanged);
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::busyChanged,
            this, &RobotService::updateQnaBusy);
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::cancellableChanged,
            this, &RobotService::speechCancellableChanged);
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::statusChanged, this, [this](const QString &message) {
        if (m_acceptSpeechTranscript && m_page == QStringLiteral("qna") && !message.isEmpty()) {
            m_qnaPrompt = listening()
                ? (m_language == QStringLiteral("vi")
                    ? QStringLiteral("Đang ghi âm. Nói câu hỏi, sau đó nhấn microphone lần nữa để kiểm tra.")
                    : QStringLiteral("Recording. Speak, then tap the microphone again to review."))
                : message;
            emit qnaPromptChanged();
        }
    });
    connect(m_laptopSpeech, &LaptopSpeechRecognizer::error, this, [this](const QString &message) {
        if (!m_acceptSpeechTranscript || m_page != QStringLiteral("qna")) return;
        m_acceptSpeechTranscript = false;
        updateQnaBusy();
        m_qnaPrompt = message;
        emit qnaPromptChanged();
    });
#endif
    m_qna = new GeminiQnaService(this);
    connect(m_qna, &GeminiQnaService::answerReady, this, [this](const QString &answer) {
        if (!m_qnaRequestActive || m_page != QStringLiteral("qna")) return;
        m_qnaRequestActive = false;
        m_qnaAnswer = answer;
        m_qnaError.clear();
        m_qnaPrompt = m_language == QStringLiteral("vi")
            ? QStringLiteral("Đã nhận câu trả lời.")
            : QStringLiteral("Answer received.");
        updateQnaBusy();
        emit qnaResultChanged();
        emit qnaPromptChanged();
        speak(answer);
    });
    connect(m_qna, &GeminiQnaService::error, this, [this](const QString &message) {
        if (!m_qnaRequestActive || m_page != QStringLiteral("qna")) return;
        m_qnaRequestActive = false;
        m_qnaAnswer.clear();
        m_qnaError = message;
        m_qnaPrompt = m_language == QStringLiteral("vi")
            ? QStringLiteral("Chưa nhận được câu trả lời. Bạn có thể thử lại.")
            : QStringLiteral("No answer received. You can retry.");
        updateQnaBusy();
        emit qnaResultChanged();
        emit qnaPromptChanged();
    });
    // Confirmation is the only automatic dispatch point for recorded questions.
    connect(this, &RobotService::speechQuestionConfirmed, this, &RobotService::askQuestion);

#ifdef ROBOT_HRI_HAS_TTS
    m_tts = new QTextToSpeech(this);
    m_tts->setVolume(static_cast<double>(m_soundVolume) / 100.0);
#endif

#ifdef ROBOT_HRI_HAS_VOSK
    m_vosk = new VoskSpeechRecognizer(this);
    connect(m_vosk, &VoskSpeechRecognizer::transcriptReady,
            this, &RobotService::beginSpeechReview);
    connect(m_vosk, &VoskSpeechRecognizer::error, this, [this](const QString &message) {
        if (!m_acceptSpeechTranscript || m_page != QStringLiteral("qna")) return;
        m_acceptSpeechTranscript = false;
        m_qnaPrompt = message;
        emit qnaPromptChanged();
    });
    connect(m_vosk, &VoskSpeechRecognizer::listeningChanged, this, &RobotService::listeningChanged);
#endif

#ifdef ROBOT_HRI_HAS_QT_MQTT
    m_mqtt = new QMqttClient(this);
    m_mqtt->setHostname(QString::fromLatin1(BrokerHost));
    m_mqtt->setPort(BrokerPort);
    // The broker drops the older of two clients with the same id, so every run gets its own.
    m_mqtt->setClientId(QStringLiteral("robothri-qt-%1").arg(QUuid::createUuid().toString().mid(1, 8)));
    m_mqtt->setUsername(QString::fromLatin1(BrokerUsername));
    m_mqtt->setPassword(QString::fromLatin1(BrokerPassword));
    connect(m_mqtt, &QMqttClient::connected, this, [this]() {
        const auto topics = {TopicArrival, TopicLocation, TopicVelocity, TopicBattery, TopicState,
                             TopicMapImage, TopicScanMap, TopicScanPose};
        for (const auto topic : topics)
        {
            m_mqtt->subscribe(QString::fromLatin1(topic));
        }
        m_tripLog.setConnected(true);
        emit connectionChanged();
    });
    connect(m_mqtt, &QMqttClient::disconnected, this, [this]() {
        m_tripLog.setConnected(false);
        emit connectionChanged();
    });
    connect(m_mqtt, &QMqttClient::messageReceived, this,
            [this](const QByteArray &message, const QMqttTopicName &topic) {
        processMqttMessage(message, topic.name());
    });

    auto *connectionTimer = new QTimer(this);
    connect(connectionTimer, &QTimer::timeout, this, &RobotService::maintainConnection);
    connectionTimer->start(ConnectionCheckMs);
    maintainConnection();
#endif
}

QString RobotService::page() const { return m_page; }

void RobotService::setPage(const QString &page)
{
    if (m_page == page)
    {
        return;
    }

    if (m_page == QStringLiteral("qna") && page != QStringLiteral("qna")) cancelSpeech();
    if (m_page == QStringLiteral("navigation") && !m_navigating)
    {
        // The next visit starts without the finished trip; it stays in the reports.
        clearPaths();
        setHomeAngle(-1);
        setNavigationMessage(t(QStringLiteral("nav_where_to_go")));
    }
    m_page = page;
    emit pageChanged();
}

QString RobotService::language() const { return m_language; }
int RobotService::languageRevision() const { return m_languageRevision; }
QVariantList RobotService::rooms() const { return m_rooms; }
QString RobotService::navigationMessage() const { return m_navigationMessage; }
QString RobotService::activeRoomKey() const { return m_activeRoomKey; }
bool RobotService::navigating() const { return m_navigating; }
QString RobotService::deliveryMessage() const { return m_deliveryMessage; }
QString RobotService::qnaPrompt() const { return m_qnaPrompt; }
bool RobotService::qnaBusy() const { return m_qnaBusy; }
QString RobotService::qnaAnswer() const { return m_qnaAnswer; }
QString RobotService::qnaError() const { return m_qnaError; }
bool RobotService::qnaRequestActive() const { return m_qnaRequestActive; }
bool RobotService::speechCancellable() const
{
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    return m_laptopSpeech != nullptr && m_laptopSpeech->isCancellable();
#else
    return false;
#endif
}

QString RobotService::speechTranscript() const { return m_speechReview->transcript(); }
bool RobotService::speechReviewActive() const { return m_speechReview->isActive(); }
int RobotService::speechReviewSeconds() const { return m_speechReview->secondsRemaining(); }
bool RobotService::speechReviewPaused() const { return m_speechReview->isPaused(); }
QString RobotService::speechConfirmedQuestion() const { return m_speechReview->confirmedQuestion(); }

bool RobotService::listening() const
{
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    return m_laptopSpeech != nullptr && m_laptopSpeech->isListening();
#elif defined(ROBOT_HRI_HAS_VOSK)
    return m_vosk != nullptr && m_vosk->isListening();
#else
    return false;
#endif
}
QString RobotService::batteryText() const
{
    return m_batteryPercent < 0 ? QStringLiteral("—") : QStringLiteral("%1%").arg(qRound(m_batteryPercent));
}
double RobotService::robotMapX() const { return m_map.toPixel(m_robotPosition).x(); }
double RobotService::robotMapY() const { return m_map.toPixel(m_robotPosition).y(); }
int RobotService::mapPixelWidth() const { return m_map.image().width(); }
int RobotService::mapPixelHeight() const { return m_map.image().height(); }
bool RobotService::robotLocated() const { return m_locationAge.isValid(); }
QString RobotService::mapName() const { return m_map.name(); }
double RobotService::robotX() const { return m_robotPosition.x(); }
double RobotService::robotY() const { return m_robotPosition.y(); }
double RobotService::robotHeading() const { return m_robotHeading; }
bool RobotService::velocityKnown() const { return m_velocityKnown; }
bool RobotService::robotMoving() const { return m_movedAge.isValid() && !m_movedAge.hasExpired(StandstillMs); }
double RobotService::leftVelocity() const { return m_leftVelocity; }
double RobotService::rightVelocity() const { return m_rightVelocity; }
QVariantList RobotService::plannedPath() const { return m_plannedPath; }
QVariantList RobotService::travelledPath() const { return m_travelledPath; }

QVariantList RobotService::mapPoints() const { return m_map.shownPoints(); }

QVariantList RobotService::tripReports() const { return m_tripReports; }

// Changes with every map, so QML loads the new image instead of the cached one.
QString RobotService::mapImageId() const { return QStringLiteral("current/%1").arg(m_mapRevision); }
QImage RobotService::mapImage() const { return m_map.image(); }
bool RobotService::soundEnabled() const { return m_soundEnabled; }
int RobotService::soundVolume() const { return m_soundVolume; }
double RobotService::navigationSpeed() const { return m_navigationSpeed; }

QString RobotService::welcomeText() const
{
    const int hour = QDateTime::currentDateTime().time().hour();
    const auto greetingKey = hour < 12 ? QStringLiteral("welcome_good_morning")
        : hour < 18 ? QStringLiteral("welcome_good_afternoon")
                    : QStringLiteral("welcome_good_evening");
    return QStringLiteral("%1! %2").arg(t(greetingKey), t(QStringLiteral("welcome_greeting")));
}

QString RobotService::t(const QString &key) const
{
    const auto value = m_translations.value(key).toString();
    return value.isEmpty() ? key : value;
}

QString RobotService::roomKeyAt(int index) const
{
    if (index < 0 || index >= m_rooms.size())
    {
        return QString();
    }

    return m_rooms.at(index).toMap().value(QStringLiteral("key")).toString();
}

void RobotService::toggleLanguage()
{
    cancelSpeech();
    m_language = m_language == QStringLiteral("vi") ? QStringLiteral("en") : QStringLiteral("vi");
    QSettings().setValue(QStringLiteral("language"), m_language);
    loadTranslations();
    m_navigationMessage = m_navigating
        ? t(QStringLiteral("nav_heading_to")).replace(QStringLiteral("{place}"), m_activeRoomKey)
        : t(QStringLiteral("nav_where_to_go"));
    if (!m_deliveryMessage.isEmpty())
    {
        m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
        emit deliveryMessageChanged();
    }
    m_qnaPrompt = t(QStringLiteral("qna_tap_microphone"));
    emit qnaPromptChanged();
    ++m_languageRevision;
    emit languageChanged();
    emit navigationMessageChanged();
}

bool RobotService::selectRoom(const QString &roomKey)
{
    if (m_navigating || roomKey.isEmpty())
    {
        return false;
    }

    if (!isConnected())
    {
        setNavigationMessage(t(QStringLiteral("nav_mqtt_connect_failed_message")));
        return false;
    }
    const QString state = m_robotState.value(QStringLiteral("state")).toString();
    if (m_robotState.value(QStringLiteral("mode")).toString() == QStringLiteral("mapping"))
    {
        setNavigationMessage(t(QStringLiteral("nav_robot_scanning")));
        return false;
    }
    if (m_map.name() != wantedMap())
    {
        setNavigationMessage(t(QStringLiteral("nav_map_loading")));
        return false;
    }
    if (!m_locationAge.isValid() || m_locationAge.hasExpired(LocationTimeoutMs))
    {
        const bool stopped = state == QStringLiteral("idle") || state == QStringLiteral("error")
            || state == QStringLiteral("offline");
        setNavigationMessage(t(stopped ? QStringLiteral("nav_robot_stopped") : QStringLiteral("nav_map_waiting_pose")));
        return false;
    }
    const QJsonArray route = m_map.route(m_robotPosition, roomKey);
    if (route.isEmpty())
    {
        setNavigationMessage(t(QStringLiteral("nav_no_route")).replace(QStringLiteral("{place}"), roomKey));
        return false;
    }

    m_homeTurnTimer->stop();
    setHomeAngle(-1);
    setManualDrive(false);
    clearPaths();
    QVector<QPointF> plan;
    for (const QJsonValue &value : route)
    {
        const QJsonObject point = value.toObject();
        plan.append(QPointF(point.value(QStringLiteral("x")).toDouble(), point.value(QStringLiteral("y")).toDouble()));
        m_plannedPath.append(m_map.toPixel(plan.last()));
    }
    m_tripLog.start(m_map, roomKey, plan);
    m_travelledPath.append(m_map.toPixel(m_robotPosition));
    emit plannedPathChanged();

    m_navigating = true;
    m_movedAge.start();
    m_activeRoomKey = roomKey;
    setNavigationMessage(t(QStringLiteral("nav_heading_to")).replace(QStringLiteral("{place}"), roomKey));
    emit navigatingChanged();
    emit activeRoomKeyChanged();
    // The robot drives by robot/waypoints. Send it once and never queue it: the robot may have
    // moved by the time an old route is delivered.
    publish(TopicWaypoints, QJsonDocument(route).toJson());
    publish(TopicGoal, QStringLiteral("\"%1\"").arg(roomKey).toUtf8());
    return true;
}

// Like the Admin GUI, this only stops waiting for the arrival. The robot has no topic to cancel a route.
void RobotService::cancelNavigation()
{
    m_homeTurnTimer->stop();
    if (!m_navigating)
    {
        return;
    }

    m_navigating = false;
    finishTrip(false);
    m_activeRoomKey.clear();
    clearPaths();
    setNavigationMessage(t(QStringLiteral("nav_where_to_go")));
    emit navigatingChanged();
    emit activeRoomKeyChanged();
    updateShownMap();
}

bool RobotService::startDelivery(const QString &roomKey,
                                  const QString &item,
                                  const QString &sender,
                                  const QString &receiver,
                                  const QString &note)
{
    Q_UNUSED(note)
    if (roomKey.isEmpty() || item.trimmed().isEmpty() || sender.trimmed().isEmpty() || receiver.trimmed().isEmpty())
    {
        m_deliveryMessage = t(QStringLiteral("deli_required_fields_message"));
        emit deliveryMessageChanged();
        return false;
    }

    // When the robot cannot go, the navigation message says why.
    const bool started = selectRoom(roomKey);
    m_deliveryMessage = started ? t(QStringLiteral("deli_delivering_now")) : m_navigationMessage;
    emit deliveryMessageChanged();
    return started;
}

void RobotService::finishDelivery()
{
    m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
    emit deliveryMessageChanged();
    cancelNavigation();
}

void RobotService::updateQnaBusy()
{
    bool busy = m_qnaRequestActive;
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    busy = busy || (m_laptopSpeech != nullptr && m_laptopSpeech->isBusy());
#endif
    if (m_qnaBusy == busy) return;
    m_qnaBusy = busy;
    emit qnaBusyChanged();
}

void RobotService::clearQnaResult()
{
    m_qnaAnswer.clear();
    m_qnaError.clear();
    m_lastQnaQuestion.clear();
    m_lastQnaLanguage.clear();
    emit qnaResultChanged();
}

void RobotService::askQuestion(const QString &question)
{
    const QString cleaned = question.trimmed();
    if (m_page != QStringLiteral("qna") || m_qnaBusy || listening() || cleaned.isEmpty()) return;
    // Preserve the confirmation boundary for callers of the existing public API.
    if (m_speechReview->isActive()) {
        m_speechReview->setTranscript(question);
        m_speechReview->confirm();
        return;
    }
    if (m_speechReview->confirmedQuestion() != cleaned) {
        m_speechReview->begin(question);
        m_speechReview->confirm();
        return;
    }
    sendQnaRequest(cleaned, m_language);
}

void RobotService::sendQnaRequest(const QString &question, const QString &language)
{
    if (m_qnaRequestActive || !m_qna) return;
    const quint64 generation = ++m_qnaGeneration;
    m_lastQnaQuestion = question;
    m_lastQnaLanguage = language;
    m_qnaAnswer.clear();
    m_qnaError.clear();
    m_qnaRequestActive = true;
    m_qnaPrompt = m_language == QStringLiteral("vi")
        ? QStringLiteral("Đang tìm câu trả lời trên laptop...")
        : QStringLiteral("Finding an answer on the laptop...");
    updateQnaBusy();
    emit qnaResultChanged();
    emit qnaPromptChanged();
    if (!m_qnaRequestActive || generation != m_qnaGeneration || m_page != QStringLiteral("qna")) return;
    m_qna->askRemote(question, language);
}

void RobotService::cancelQnaRequest()
{
    if (!m_qnaRequestActive) return;
    ++m_qnaGeneration;
    m_qnaRequestActive = false;
    m_qna->cancel();
    m_qnaAnswer.clear();
    m_qnaError = m_language == QStringLiteral("vi")
        ? QStringLiteral("Đã dừng chờ câu trả lời. Bạn có thể gửi lại câu hỏi.")
        : QStringLiteral("Stopped waiting for an answer. You can retry this question.");
    m_qnaPrompt = m_language == QStringLiteral("vi")
        ? QStringLiteral("Đã hủy yêu cầu trả lời.")
        : QStringLiteral("Answer request cancelled.");
    updateQnaBusy();
    emit qnaResultChanged();
    emit qnaPromptChanged();
}

void RobotService::retryQnaRequest()
{
    if (m_page != QStringLiteral("qna") || m_qnaBusy || listening()
        || m_lastQnaQuestion.isEmpty() || m_lastQnaLanguage != m_language) return;
    sendQnaRequest(m_lastQnaQuestion, m_lastQnaLanguage);
}

void RobotService::cancelSpeech()
{
    m_acceptSpeechTranscript = false;
    cancelSpeechReview();
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    if (m_laptopSpeech != nullptr) m_laptopSpeech->cancel();
#elif defined(ROBOT_HRI_HAS_VOSK)
    if (m_vosk != nullptr && m_vosk->isListening()) m_vosk->stop();
#endif
}

void RobotService::beginSpeechReview(const QString &text)
{
    if (!m_acceptSpeechTranscript || m_page != QStringLiteral("qna")) return;
    m_acceptSpeechTranscript = false;
    m_speechReview->begin(text);
    m_qnaPrompt = m_language == QStringLiteral("vi")
        ? QStringLiteral("Kiểm tra lại nội dung bên dưới trước khi xác nhận.")
        : QStringLiteral("Review the text below before confirming.");
    emit qnaPromptChanged();
}

void RobotService::setSpeechTranscript(const QString &text)
{
    m_speechReview->setTranscript(text);
}

void RobotService::noteSpeechReviewActivity()
{
    m_speechReview->noteActivity();
}

void RobotService::setSpeechReviewPaused(bool paused)
{
    m_speechReview->setPaused(paused);
}

void RobotService::confirmSpeechReview()
{
    m_speechReview->confirm();
}

void RobotService::cancelSpeechReview()
{
    cancelQnaRequest();
    clearQnaResult();
    m_speechReview->cancel();
    m_qnaPrompt = m_language == QStringLiteral("vi")
        ? QStringLiteral("Đã hủy. Nhấn microphone để ghi âm câu hỏi.")
        : QStringLiteral("Cancelled. Tap the microphone to record your question.");
    emit qnaPromptChanged();
}

void RobotService::rerecordSpeech()
{
    if (m_qnaBusy || listening()) return;
    clearQnaResult();
    m_speechReview->clear();
    toggleListening();
}

void RobotService::toggleListening()
{
    if (m_page != QStringLiteral("qna")) return;
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
    if (!m_laptopSpeech) return;
    if (m_laptopSpeech->isListening()) {
        m_laptopSpeech->stop();
        return;
    }
    if (m_qnaBusy || m_laptopSpeech->isBusy()) return;
    clearQnaResult();
    m_speechReview->clear();
    m_acceptSpeechTranscript = true;
    m_laptopSpeech->start(m_language);
#elif defined(ROBOT_HRI_HAS_VOSK)
    if (m_vosk == nullptr)
    {
        return;
    }
    if (m_vosk->isListening())
    {
        m_vosk->stop();
        return;
    }
    clearQnaResult();
    m_speechReview->clear();
    m_acceptSpeechTranscript = true;
    m_qnaPrompt = t(QStringLiteral("qna_listening"));
    emit qnaPromptChanged();
    m_vosk->start(m_language);
#else
    m_qnaPrompt = t(QStringLiteral("error_speech_unavailable"));
    emit qnaPromptChanged();
#endif
}

void RobotService::speakQnaAnswer()
{
    speak(m_qnaAnswer.isEmpty() ? m_qnaPrompt : m_qnaAnswer);
}

void RobotService::speakText(const QString &text)
{
    speak(text);
}

QVariantMap RobotService::loadSetupDraft() const
{
    QSettings settings;
    QVariantMap values;
    settings.beginGroup(QStringLiteral("setupDraft"));
    const QStringList keys = settings.childKeys();
    for (const QString &key : keys)
    {
        values.insert(key, settings.value(key));
    }
    settings.endGroup();
    return values;
}

void RobotService::saveSetupDraft(const QVariantMap &values)
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("setupDraft"));
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        settings.setValue(it.key(), it.value());
    }
    settings.endGroup();
    settings.sync();
}

void RobotService::setSoundEnabled(bool enabled)
{
    if (m_soundEnabled == enabled)
    {
        return;
    }

    m_soundEnabled = enabled;
    QSettings().setValue(QStringLiteral("soundEnabled"), enabled);
    emit settingsChanged();
}

void RobotService::setSoundVolume(int volume)
{
    const int clamped = qBound(0, volume, 100);
    if (m_soundVolume == clamped)
    {
        return;
    }

    m_soundVolume = clamped;
    QSettings().setValue(QStringLiteral("soundVolume"), clamped);
#ifdef ROBOT_HRI_HAS_TTS
    if (m_tts != nullptr)
    {
        m_tts->setVolume(static_cast<double>(clamped) / 100.0);
    }
#endif
    emit settingsChanged();
}

void RobotService::setNavigationSpeed(double speed)
{
    const double clamped = qBound(0.0, speed, 5.0);
    if (qFuzzyCompare(m_navigationSpeed, clamped))
    {
        return;
    }

    m_navigationSpeed = clamped;
    QSettings().setValue(QStringLiteral("navigationSpeed"), clamped);
    emit settingsChanged();
}

void RobotService::loadTranslations()
{
    const QString resourcePath = m_language == QStringLiteral("en")
        ? QStringLiteral(":/i18n/en-US.json")
        : QStringLiteral(":/i18n/vi-VN.json");
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        m_translations = {};
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    m_translations = document.object();
}

void RobotService::maintainConnection()
{
#ifdef ROBOT_HRI_HAS_QT_MQTT
    if (m_mqtt->state() == QMqttClient::Connected)
    {
        updateShownMap(); // asks again for a map image that has not arrived
        return;
    }

    if (m_mqtt->state() == QMqttClient::Connecting)
    {
        m_mqtt->disconnectFromHost();
    }
    m_mqtt->connectToHost();
#endif
}

bool RobotService::isConnected() const
{
#ifdef ROBOT_HRI_HAS_QT_MQTT
    return m_mqtt->state() == QMqttClient::Connected;
#else
    return false;
#endif
}

void RobotService::publish(const char *topic, const QByteArray &payload, quint8 qos)
{
#ifdef ROBOT_HRI_HAS_QT_MQTT
    m_mqtt->publish(QString::fromLatin1(topic), payload, qos, false);
#else
    Q_UNUSED(topic)
    Q_UNUSED(payload)
    Q_UNUSED(qos)
#endif
}

void RobotService::pickMap(const QString &name)
{
    m_pickedMap = name;
    updateShownMap();
}

QString RobotService::wantedMap() const
{
    const QString state = m_lastOnlineState.value(QStringLiteral("state")).toString();
    const QString running = m_lastOnlineState.value(QStringLiteral("map")).toString();
    const bool active = state == QStringLiteral("starting") || state == QStringLiteral("running")
        || state == QStringLiteral("stopping");
    if (active && !running.isEmpty()
        && m_lastOnlineState.value(QStringLiteral("mode")).toString() == QStringLiteral("nav"))
    {
        return running;
    }
    return m_pickedMap;
}

QString RobotService::pickedMap() const { return m_pickedMap; }
const RobotMap &RobotService::map() const { return m_map; }
QJsonObject RobotService::robotState() const { return m_robotState; }
bool RobotService::manualDrive() const { return m_manualDrive; }
int RobotService::homeAngle() const { return m_homeAngle; }

bool RobotService::sendCommand(const QJsonObject &command)
{
    if (!isConnected())
    {
        return false;
    }
    publish(TopicCommand, QJsonDocument(command).toJson(QJsonDocument::Compact), 1);
    return true;
}

void RobotService::setManualDrive(bool manual)
{
    if (m_manualDrive == manual || !isConnected())
    {
        return;
    }
    m_manualDrive = manual;
    if (manual)
    {
        m_tripLog.noteManualDrive();
        m_homeTurnTimer->stop();
    }
    publish(TopicDriveMode, manual ? "1" : "2");
    emit manualDriveChanged();
}

void RobotService::setHomeAngle(int angle)
{
    if (m_homeAngle != angle)
    {
        m_homeAngle = angle;
        emit homeAngleChanged();
    }
}

void RobotService::finishTrip(bool arrived)
{
    double heading = 0;
    double headingError = -1;
    if (m_map.goalHeading(m_activeRoomKey, &heading))
    {
        headingError = std::fabs(std::remainder(m_robotHeading - heading, 360.0));
    }
    const QJsonObject report = m_tripLog.finish(arrived, headingError);
    if (!report.isEmpty())
    {
        m_tripReports.prepend(report.toVariantMap());
        emit tripReportsChanged();
    }
}

// At Home the robot turns to face wp15, the start of its next route. Only maps with a wp15 have this.
void RobotService::turnAtHome()
{
    double heading = 0;
    if (m_map.goalHeading(QStringLiteral("Home"), &heading))
    {
        return; // the robot already turned to the heading somebody set for Home
    }
    QPointF home;
    QPointF next;
    if (!m_map.pointPosition(QStringLiteral("Home"), &home) || !m_map.pointPosition(QStringLiteral("wp15"), &next))
    {
        return;
    }
    const double degreesPerRadian = 180.0 / std::acos(-1.0);
    const double turn = std::atan2(next.y() - home.y(), next.x() - home.x()) * degreesPerRadian - m_robotHeading;
    setHomeAngle(static_cast<int>(std::fmod(std::fmod(turn, 360.0) + 360.0, 360.0)));
    m_homeTurn = QByteArray::number(m_homeAngle);
    publish(TopicTurn, m_homeTurn);
    m_homeTurnTimer->start(HomeTurnRepeatMs);
}

void RobotService::reloadPoints()
{
    m_map.loadStops();
    m_receivedMap.loadStops();
    updateRooms();
    emit mapChanged();
}

// After the robot deleted a map: a new map may get the same name.
void RobotService::forgetMap(const QString &name)
{
    if (m_receivedMap.name() == name)
    {
        m_receivedMap = RobotMap();
    }
    if (m_pickedMap == name)
    {
        pickMap(QStringLiteral("b1_lab_map"));
    }
}

void RobotService::updateShownMap()
{
    const QString wanted = wantedMap();
    if (m_navigating || wanted == m_map.name())
    {
        return;
    }

    if (RobotMap::isBundled(wanted))
    {
        setMap(RobotMap::bundled(wanted));
    }
    else if (m_receivedMap.name() == wanted)
    {
        setMap(m_receivedMap);
    }
    else if (isConnected() && (m_requestedMap != wanted || m_mapRequestAge.hasExpired(MapRequestIntervalMs)))
    {
        m_requestedMap = wanted;
        m_mapRequestAge.start();
        const QJsonObject command = {{QStringLiteral("cmd"), QStringLiteral("get_map")},
                                     {QStringLiteral("map"), wanted}};
        publish(TopicCommand, QJsonDocument(command).toJson(QJsonDocument::Compact), 1);
    }
}

void RobotService::setMap(const RobotMap &map)
{
    m_map = map;
    ++m_mapRevision;
    m_locationAge.invalidate(); // metres on the previous map mean another place here
    updateRooms();
    clearPaths();
    emit mapChanged();
    emit robotStatusChanged();
}

void RobotService::updateRooms()
{
    m_rooms.clear();
    const QStringList goals = m_map.goalNames().mid(0, MaxRooms);
    for (const QString &goal : goals)
    {
        m_rooms.append(QVariantMap{{QStringLiteral("key"), goal}, {QStringLiteral("name"), goal}});
    }
}

void RobotService::clearPaths()
{
    m_plannedPath.clear();
    m_travelledPath.clear();
    emit plannedPathChanged();
    emit travelledPathChanged();
}

void RobotService::recordTravelledPath()
{
    if (!m_navigating || m_travelledPath.isEmpty())
    {
        return;
    }

    const QPointF position = m_map.toPixel(m_robotPosition);
    const QPointF moved = position - m_travelledPath.last().toPointF();
    if (std::hypot(moved.x(), moved.y()) > TravelledPathStep)
    {
        m_travelledPath.append(position);
        emit travelledPathChanged();
    }
}

void RobotService::speak(const QString &text)
{
#ifdef ROBOT_HRI_HAS_TTS
    if (m_tts == nullptr || !m_soundEnabled || text.trimmed().isEmpty())
    {
        return;
    }

    m_tts->stop();
    m_tts->setLocale(m_language == QStringLiteral("vi")
        ? QLocale(QStringLiteral("vi_VN"))
        : QLocale(QStringLiteral("en_US")));
    m_tts->say(text);
#else
    Q_UNUSED(text)
#endif
}

void RobotService::processMqttMessage(const QByteArray &message, const QString &topic)
{
    const QByteArray trimmed = message.trimmed();
    if (topic == QString::fromLatin1(TopicBattery))
    {
        // {"battery": 87}, {"percentage": 87} or 87
        const QJsonObject battery = QJsonDocument::fromJson(trimmed).object();
        const QJsonValue value = battery.contains(QStringLiteral("battery"))
            ? battery.value(QStringLiteral("battery"))
            : battery.value(QStringLiteral("percentage"));
        bool ok = value.isDouble();
        const double percent = ok ? value.toDouble() : QString::fromUtf8(trimmed).toDouble(&ok);
        if (ok)
        {
            m_batteryPercent = qBound(0.0, percent, 100.0);
            emit robotStatusChanged();
        }
        return;
    }

    if (topic == QString::fromLatin1(TopicLocation))
    {
        const QJsonObject location = QJsonDocument::fromJson(trimmed).object();
        const QJsonValue x = location.value(QStringLiteral("x"));
        const QJsonValue y = location.value(QStringLiteral("y"));
        if (x.isDouble() && y.isDouble())
        {
            m_robotPosition = QPointF(x.toDouble(), y.toDouble());
            m_robotHeading = location.value(QStringLiteral("theta")).toDouble(m_robotHeading);
            if (!m_locationAge.isValid())
            {
                m_restPosition = m_robotPosition; // the first position is not a movement
            }
            else if (QLineF(m_restPosition, m_robotPosition).length() > MovedMeters)
            {
                m_restPosition = m_robotPosition;
                m_movedAge.start();
            }
            m_locationAge.start();
            recordTravelledPath();
            m_tripLog.addPosition(m_robotPosition);
            emit robotStatusChanged();
        }
        return;
    }

    if (topic == QString::fromLatin1(TopicVelocity))
    {
        const QJsonObject velocity = QJsonDocument::fromJson(trimmed).object();
        const QJsonValue left = velocity.value(QStringLiteral("left"));
        const QJsonValue right = velocity.value(QStringLiteral("right"));
        if (left.isDouble() && right.isDouble())
        {
            m_velocityKnown = true;
            m_leftVelocity = left.toDouble();
            m_rightVelocity = right.toDouble();
            if (qMax(qAbs(m_leftVelocity), qAbs(m_rightVelocity)) > MovingVelocity)
            {
                m_movedAge.start();
            }
            emit robotStatusChanged();
        }
        return;
    }

    if (topic == QString::fromLatin1(TopicState))
    {
        const QJsonObject state = QJsonDocument::fromJson(trimmed).object();
        if (state.isEmpty())
        {
            return;
        }
        m_robotState = state;
        // Offline: keep the last known map.
        if (state.value(QStringLiteral("state")).toString() != QStringLiteral("offline"))
        {
            m_lastOnlineState = state;
            updateShownMap();
        }
        emit robotStateChanged();
        return;
    }

    if (topic == QString::fromLatin1(TopicScanMap))
    {
        emit scanMapReceived(QJsonDocument::fromJson(trimmed).object());
        return;
    }

    if (topic == QString::fromLatin1(TopicScanPose))
    {
        emit scanPoseReceived(QJsonDocument::fromJson(trimmed).object());
        return;
    }

    if (topic == QString::fromLatin1(TopicMapImage))
    {
        const RobotMap map = RobotMap::fromMessage(QJsonDocument::fromJson(trimmed).object());
        if (map.isValid())
        {
            m_receivedMap = map;
            if (map.name() == m_map.name() && !RobotMap::isBundled(map.name()))
            {
                setMap(map); // scanned again under the same name
            }
            updateShownMap();
        }
        return;
    }

    if (topic == QString::fromLatin1(TopicArrival) && m_navigating
        && QString::fromUtf8(trimmed).remove(QLatin1Char('"')).compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0)
    {
        const QString destination = m_activeRoomKey;
        m_navigating = false;
        finishTrip(true);
        m_activeRoomKey.clear();
        if (destination == QStringLiteral("Home"))
        {
            turnAtHome();
        }
        setNavigationMessage(t(QStringLiteral("nav_arrived_ready")).replace(QStringLiteral("{place}"), destination));
        emit navigatingChanged();
        emit activeRoomKeyChanged();
        updateShownMap();
    }
}

void RobotService::setNavigationMessage(const QString &message)
{
    if (m_navigationMessage == message)
    {
        return;
    }

    m_navigationMessage = message;
    emit navigationMessageChanged();
}
