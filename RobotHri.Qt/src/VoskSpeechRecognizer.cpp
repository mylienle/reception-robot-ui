#include "VoskSpeechRecognizer.h"
#include "Environment.h"
#ifdef ROBOT_HRI_HAS_VOSK
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <vosk_api.h>

VoskSpeechWorker::~VoskSpeechWorker()
{
    releaseSession();
    if (m_model) vosk_model_free(m_model);
}

void VoskSpeechWorker::appendResult(const char *json)
{
    const QString text = QJsonDocument::fromJson(QByteArray(json))
        .object().value(QStringLiteral("text")).toString().trimmed();
    if (!text.isEmpty()) m_segments.append(text);
}

void VoskSpeechWorker::releaseSession()
{
    // Disconnect before stop(): the audio backend may emit stateChanged().
    if (m_audio) {
        disconnect(m_audio, nullptr, this, nullptr);
        if (m_device) disconnect(m_device, nullptr, this, nullptr);
        m_audio->stop();
        m_audio->deleteLater();
        m_audio = nullptr;
    }
    m_device = nullptr;
    if (m_recognizer) {
        vosk_recognizer_free(m_recognizer);
        m_recognizer = nullptr;
    }
}

void VoskSpeechWorker::fail(const QString &message)
{
    releaseSession();
    m_segments.clear();
    emit stopped();
    emit error(message);
}

void VoskSpeechWorker::start(const QString &language)
{
    if (m_audio) return;
    m_segments.clear();
    const QString path = environmentValue(language == QStringLiteral("vi")
        ? "VOSK_MODEL_VI" : "VOSK_MODEL_EN");
    if (path.isEmpty()) {
        fail(QStringLiteral("Vosk model path is not configured."));
        return;
    }
    // Keep the selected model loaded between recordings.
    if (!m_model || path != m_modelPath) {
        if (m_model) vosk_model_free(m_model);
        m_model = nullptr;
        m_modelPath.clear();
        qInfo() << "Loading Vosk model on speech worker:" << path;
        const QByteArray encodedPath = path.toUtf8();
        m_model = vosk_model_new(encodedPath.constData());
        if (!m_model) {
            fail(QStringLiteral("Could not load the configured Vosk model."));
            return;
        }
        m_modelPath = path;
    }
    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec(QStringLiteral("audio/pcm"));
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);
    const QAudioDeviceInfo device = QAudioDeviceInfo::defaultInputDevice();
    if (device.isNull()) {
        fail(QStringLiteral("No default microphone is available."));
        return;
    }
    if (!device.isFormatSupported(format)) format = device.nearestFormat(format);
    if (format.channelCount() != 1 || format.sampleSize() != 16
        || format.sampleType() != QAudioFormat::SignedInt
        || format.byteOrder() != QAudioFormat::LittleEndian
        || format.codec() != QStringLiteral("audio/pcm")
        || format.sampleRate() <= 0) {
        fail(QStringLiteral("Select a microphone providing signed 16-bit little-endian mono PCM."));
        return;
    }
    m_recognizer = vosk_recognizer_new(m_model, float(format.sampleRate()));
    if (!m_recognizer) {
        fail(QStringLiteral("Could not create the Vosk recognizer."));
        return;
    }
    m_audio = new QAudioInput(device, format, this);
    m_device = m_audio->start();
    if (!m_device || m_audio->error() != QAudio::NoError) {
        fail(QStringLiteral("Could not start the microphone."));
        return;
    }
    connect(m_device, &QIODevice::readyRead, this, &VoskSpeechWorker::processAudio);
    connect(m_audio, &QAudioInput::stateChanged, this, [this](QAudio::State state) {
        if (state == QAudio::StoppedState && m_audio
            && m_audio->error() != QAudio::NoError)
            fail(QStringLiteral("Microphone capture stopped with an audio error."));
    });
    qInfo() << "Vosk recording started:" << device.deviceName()
            << format.sampleRate() << "Hz; tap the microphone again to submit.";
}

bool VoskSpeechWorker::acceptAudio(const QByteArray &audio)
{
    if (audio.isEmpty()) return true;
    const int result = vosk_recognizer_accept_waveform(
        m_recognizer, audio.constData(), audio.size());
    if (result < 0) return false;
    if (result == 1) appendResult(vosk_recognizer_result(m_recognizer));
    return true;
}

void VoskSpeechWorker::processAudio()
{
    if (m_device && m_recognizer && !acceptAudio(m_device->readAll()))
        fail(QStringLiteral("Vosk could not decode the captured audio."));
}

void VoskSpeechWorker::stop()
{
    if (!m_recognizer) {
        emit stopped();
        return;
    }
    if (m_device && !acceptAudio(m_device->readAll())) {
        fail(QStringLiteral("Vosk could not decode the captured audio."));
        return;
    }
    appendResult(vosk_recognizer_final_result(m_recognizer));
    const QString text = m_segments.join(QLatin1Char(' ')).trimmed();
    releaseSession();
    m_segments.clear();
    emit stopped();
    if (!text.isEmpty()) {
        qInfo().noquote() << "Vosk transcript:" << text;
        emit transcriptReady(text);
    } else {
        emit error(QStringLiteral("No speech recognized. Try again and check the microphone input."));
    }
}

VoskSpeechRecognizer::VoskSpeechRecognizer(QObject *parent) : QObject(parent)
{
    m_worker = new VoskSpeechWorker;
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &VoskSpeechRecognizer::startRequested,
            m_worker, &VoskSpeechWorker::start, Qt::QueuedConnection);
    connect(this, &VoskSpeechRecognizer::stopRequested,
            m_worker, &VoskSpeechWorker::stop, Qt::QueuedConnection);
    connect(m_worker, &VoskSpeechWorker::transcriptReady,
            this, &VoskSpeechRecognizer::transcriptReady);
    connect(m_worker, &VoskSpeechWorker::error,
            this, &VoskSpeechRecognizer::error);
    connect(m_worker, &VoskSpeechWorker::stopped, this, [this]() {
        m_stopping = false;
        if (m_listening) {
            m_listening = false;
            emit listeningChanged();
        }
    });
    m_thread.setObjectName(QStringLiteral("VoskSpeechWorker"));
    m_thread.start();
}

VoskSpeechRecognizer::~VoskSpeechRecognizer()
{
    // No forced thread termination; cleanup runs in the worker thread.
    m_thread.quit();
    m_thread.wait();
}

bool VoskSpeechRecognizer::isListening() const { return m_listening; }

void VoskSpeechRecognizer::start(const QString &language)
{
    if (m_listening) return;
    m_listening = true;
    m_stopping = false;
    emit listeningChanged();
    emit startRequested(language);
}

void VoskSpeechRecognizer::stop()
{
    if (!m_listening || m_stopping) return;
    m_stopping = true;
    emit stopRequested();
}
#endif
