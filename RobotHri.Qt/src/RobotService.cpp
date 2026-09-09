#include "RobotService.h"
#include "GeminiQnaService.h"
#ifdef ROBOT_HRI_HAS_VOSK
#include "VoskSpeechRecognizer.h"
#endif

#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QLocale>
#include <QSettings>

#ifdef ROBOT_HRI_HAS_QT_MQTT
#include <QMqttClient>
#endif
#ifdef ROBOT_HRI_HAS_TTS
#include <QTextToSpeech>
#endif

namespace
{
constexpr auto BrokerHost = "45.117.177.157";
constexpr quint16 BrokerPort = 1883;
constexpr auto BrokerClientId = "robothri-qt";
constexpr auto BrokerPassword = "viam1234";
constexpr auto TopicGoal = "robot/goal";
constexpr auto TopicArrival = "robot/arrival";
constexpr auto TopicLocation = "robot/location";
constexpr auto TopicBattery = "robot/status/battery";

QVariantMap room(const QString &key, const QString &translationKey)
{
    return {{QStringLiteral("key"), key}, {QStringLiteral("translationKey"), translationKey}};
}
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

    m_rooms = {
        room(QStringLiteral("RoomWaterIntake"), QStringLiteral("nav_room_water_intake")),
        room(QStringLiteral("RoomChemistryHall"), QStringLiteral("nav_room_chemistry_hall")),
        room(QStringLiteral("RoomRestroom"), QStringLiteral("nav_room_restroom")),
        room(QStringLiteral("RoomStairs"), QStringLiteral("nav_room_stairs")),
        room(QStringLiteral("RoomRoboticsLab"), QStringLiteral("nav_room_robotics_lab")),
        room(QStringLiteral("RoomElectricalLab"), QStringLiteral("nav_room_electrical_lab")),
        room(QStringLiteral("RoomHome"), QStringLiteral("nav_room_home"))
    };

    loadTranslations();
    m_navigationMessage = t(QStringLiteral("nav_where_to_go"));
    m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
    m_qnaPrompt = t(QStringLiteral("qna_tap_microphone"));
    m_soundEnabled = settings.value(QStringLiteral("soundEnabled"), true).toBool();
    m_soundVolume = settings.value(QStringLiteral("soundVolume"), 100).toInt();
    m_navigationSpeed = settings.value(QStringLiteral("navigationSpeed"), 1.0).toDouble();

    const QImage map(QStringLiteral(":/maps/map_b1.pgm"));
    m_mapWidth = map.width();
    m_mapHeight = map.height();

    m_qna = new GeminiQnaService(this);
    connect(m_qna, &GeminiQnaService::answerReady, this, [this](const QString &answer) {
        m_qnaBusy = false;
        m_qnaPrompt = answer;
        emit qnaBusyChanged();
        emit qnaPromptChanged();
        speak(answer);
    });

#ifdef ROBOT_HRI_HAS_TTS
    m_tts = new QTextToSpeech(this);
    m_tts->setVolume(static_cast<double>(m_soundVolume) / 100.0);
#endif

#ifdef ROBOT_HRI_HAS_VOSK
    m_vosk = new VoskSpeechRecognizer(this);
    connect(m_vosk, &VoskSpeechRecognizer::transcriptReady, this, [this](const QString &text) {
        askQuestion(text);
    });
    connect(m_vosk, &VoskSpeechRecognizer::error, this, [this](const QString &message) {
        m_qnaPrompt = message;
        emit qnaPromptChanged();
    });
    connect(m_vosk, &VoskSpeechRecognizer::listeningChanged, this, &RobotService::listeningChanged);
#endif

#ifdef ROBOT_HRI_HAS_QT_MQTT
    m_mqtt = new QMqttClient(this);
    m_mqtt->setHostname(QString::fromLatin1(BrokerHost));
    m_mqtt->setPort(BrokerPort);
    m_mqtt->setClientId(QString::fromLatin1(BrokerClientId));
    m_mqtt->setUsername(QString::fromLatin1(BrokerClientId));
    m_mqtt->setPassword(QString::fromLatin1(BrokerPassword));
    connect(m_mqtt, &QMqttClient::connected, this, [this]() {
        m_mqtt->subscribe(QString::fromLatin1(TopicArrival));
        m_mqtt->subscribe(QString::fromLatin1(TopicLocation));
        m_mqtt->subscribe(QString::fromLatin1(TopicBattery));
        if (m_pendingGoal.isEmpty())
        {
            return;
        }

        m_mqtt->publish(QString::fromLatin1(TopicGoal),
                        QStringLiteral("\"%1\"").arg(m_pendingGoal).toUtf8(),
                        0,
                        false);
        m_pendingGoal.clear();
    });
    connect(m_mqtt, &QMqttClient::messageReceived, this,
            [this](const QByteArray &message, const QMqttTopicName &topic) {
        processMqttMessage(message, topic.name());
    });
#endif
}

QString RobotService::page() const { return m_page; }

void RobotService::setPage(const QString &page)
{
    if (m_page == page)
    {
        return;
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
bool RobotService::listening() const
{
#ifdef ROBOT_HRI_HAS_VOSK
    return m_vosk != nullptr && m_vosk->isListening();
#else
    return false;
#endif
}
QString RobotService::batteryText() const
{
    return m_batteryPercent < 0 ? QStringLiteral("—") : QStringLiteral("%1%").arg(qRound(m_batteryPercent));
}
double RobotService::robotMapX() const
{
    return m_mapResolution <= 0 ? 0 : (m_robotX - m_mapOriginX) / m_mapResolution;
}
double RobotService::robotMapY() const
{
    return m_mapResolution <= 0 ? 0 : m_mapHeight - (m_robotY - m_mapOriginY) / m_mapResolution;
}
int RobotService::mapPixelWidth() const { return m_mapWidth; }
int RobotService::mapPixelHeight() const { return m_mapHeight; }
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
    m_language = m_language == QStringLiteral("vi") ? QStringLiteral("en") : QStringLiteral("vi");
    QSettings().setValue(QStringLiteral("language"), m_language);
    loadTranslations();
    m_navigationMessage = m_navigating
        ? t(QStringLiteral("nav_heading_to")).replace(QStringLiteral("{place}"), roomName(m_activeRoomKey))
        : t(QStringLiteral("nav_where_to_go"));
    if (!m_deliveryMessage.isEmpty())
    {
        m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
        emit deliveryMessageChanged();
    }
    ++m_languageRevision;
    emit languageChanged();
    emit navigationMessageChanged();
}

void RobotService::selectRoom(const QString &roomKey)
{
    if (m_navigating || roomKey.isEmpty())
    {
        return;
    }

    m_navigating = true;
    m_activeRoomKey = roomKey;
    setNavigationMessage(t(QStringLiteral("nav_heading_to")).replace(QStringLiteral("{place}"), roomName(roomKey)));
    emit navigatingChanged();
    emit activeRoomKeyChanged();
    publishGoal(roomKey);
}

void RobotService::cancelNavigation()
{
    if (!m_navigating)
    {
        return;
    }

    m_navigating = false;
    m_activeRoomKey.clear();
    setNavigationMessage(t(QStringLiteral("nav_where_to_go")));
    emit navigatingChanged();
    emit activeRoomKeyChanged();
}

void RobotService::startDelivery(const QString &roomKey,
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
        return;
    }

    m_deliveryMessage = t(QStringLiteral("deli_delivering_now"));
    emit deliveryMessageChanged();
    selectRoom(roomKey);
}

void RobotService::finishDelivery()
{
    m_deliveryMessage = t(QStringLiteral("deli_get_ready"));
    emit deliveryMessageChanged();
    cancelNavigation();
}

void RobotService::askQuestion(const QString &question)
{
    if (m_qnaBusy || question.trimmed().isEmpty())
    {
        return;
    }

    m_qnaBusy = true;
    m_qnaPrompt = t(QStringLiteral("qna_finding_answer"));
    emit qnaBusyChanged();
    emit qnaPromptChanged();
    m_qna->ask(question, m_language);
}

void RobotService::toggleListening()
{
#ifdef ROBOT_HRI_HAS_VOSK
    if (m_vosk == nullptr)
    {
        return;
    }
    if (m_vosk->isListening())
    {
        m_vosk->stop();
        return;
    }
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
    speak(m_qnaPrompt);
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

QString RobotService::roomName(const QString &roomKey) const
{
    for (const QVariant &value : m_rooms)
    {
        const QVariantMap item = value.toMap();
        if (item.value(QStringLiteral("key")).toString() == roomKey)
        {
            return t(item.value(QStringLiteral("translationKey")).toString());
        }
    }
    return roomKey;
}

void RobotService::publishGoal(const QString &roomKey)
{
#ifdef ROBOT_HRI_HAS_QT_MQTT
    if (m_mqtt->state() == QMqttClient::Connected)
    {
        m_mqtt->publish(QString::fromLatin1(TopicGoal),
                        QStringLiteral("\"%1\"").arg(roomKey).toUtf8(),
                        0,
                        false);
        return;
    }

    m_pendingGoal = roomKey;
    if (m_mqtt->state() == QMqttClient::Disconnected)
    {
        m_mqtt->connectToHost();
    }
#else
    Q_UNUSED(roomKey)
#endif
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
        bool ok = false;
        const double percent = QString::fromUtf8(trimmed).toDouble(&ok);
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
        if (!location.isEmpty())
        {
            m_robotX = location.value(QStringLiteral("x")).toDouble(m_robotX);
            m_robotY = location.value(QStringLiteral("y")).toDouble(m_robotY);
            m_robotTheta = location.value(QStringLiteral("theta")).toDouble(m_robotTheta);
            emit robotStatusChanged();
        }
        return;
    }

    if (topic == QString::fromLatin1(TopicArrival)
        && QString::fromUtf8(trimmed).remove(QLatin1Char('"')).compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0)
    {
        const QString destination = roomName(m_activeRoomKey);
        m_navigating = false;
        m_activeRoomKey.clear();
        setNavigationMessage(t(QStringLiteral("nav_arrived_ready")).replace(QStringLiteral("{place}"), destination));
        emit navigatingChanged();
        emit activeRoomKeyChanged();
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
