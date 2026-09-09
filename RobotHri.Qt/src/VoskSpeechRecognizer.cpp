#include "VoskSpeechRecognizer.h"
#include "Environment.h"

#ifdef ROBOT_HRI_HAS_VOSK
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QJsonDocument>
#include <QJsonObject>

#include <vosk_api.h>

VoskSpeechRecognizer::VoskSpeechRecognizer(QObject *parent)
    : QObject(parent)
{
}

VoskSpeechRecognizer::~VoskSpeechRecognizer()
{
    stop();
}

bool VoskSpeechRecognizer::isListening() const
{
    return m_listening;
}

void VoskSpeechRecognizer::start(const QString &language)
{
    if (m_listening)
    {
        return;
    }

    const QString modelPath = environmentValue(language == QStringLiteral("vi")
        ? "VOSK_MODEL_VI"
        : "VOSK_MODEL_EN");
    if (modelPath.isEmpty())
    {
        emit error(QStringLiteral("Vosk model path is not configured."));
        return;
    }

    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec(QStringLiteral("audio/pcm"));
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);

    const QAudioDeviceInfo deviceInfo = QAudioDeviceInfo::defaultInputDevice();
    if (!deviceInfo.isFormatSupported(format))
    {
        format = deviceInfo.nearestFormat(format);
    }
    if (format.channelCount() != 1 || format.sampleSize() != 16)
    {
        emit error(QStringLiteral("The default microphone does not provide a Vosk-compatible PCM format."));
        return;
    }

    m_model = vosk_model_new(qPrintable(modelPath));
    if (m_model == nullptr)
    {
        emit error(QStringLiteral("Could not load the configured Vosk model."));
        return;
    }
    m_recognizer = vosk_recognizer_new(m_model, static_cast<float>(format.sampleRate()));
    m_audio = new QAudioInput(deviceInfo, format, this);
    m_device = m_audio->start();
    if (m_device == nullptr)
    {
        emit error(QStringLiteral("Could not start the microphone."));
        releaseRecognizer();
        return;
    }

    connect(m_device, &QIODevice::readyRead, this, &VoskSpeechRecognizer::processAudio);
    m_listening = true;
    emit listeningChanged();
}

void VoskSpeechRecognizer::stop()
{
    if (!m_listening)
    {
        return;
    }

    if (m_recognizer != nullptr)
    {
        const QByteArray finalResult(vosk_recognizer_final_result(m_recognizer));
        const QJsonObject result = QJsonDocument::fromJson(finalResult).object();
        const QString text = result.value(QStringLiteral("text")).toString().trimmed();
        if (!text.isEmpty())
        {
            emit transcriptReady(text);
        }
    }
    if (m_audio != nullptr)
    {
        m_audio->stop();
        m_audio->deleteLater();
        m_audio = nullptr;
    }
    m_device = nullptr;
    releaseRecognizer();
    m_listening = false;
    emit listeningChanged();
}

void VoskSpeechRecognizer::processAudio()
{
    if (m_device == nullptr || m_recognizer == nullptr)
    {
        return;
    }

    const QByteArray audio = m_device->readAll();
    if (!audio.isEmpty())
    {
        vosk_recognizer_accept_waveform(m_recognizer, audio.constData(), audio.size());
    }
}

void VoskSpeechRecognizer::releaseRecognizer()
{
    if (m_recognizer != nullptr)
    {
        vosk_recognizer_free(m_recognizer);
        m_recognizer = nullptr;
    }
    if (m_model != nullptr)
    {
        vosk_model_free(m_model);
        m_model = nullptr;
    }
}
#endif
