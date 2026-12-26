#include "LaptopSpeechRecognizer.h"
#include "Environment.h"
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
#include <QDataStream>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTimer>
#include <QUrlQuery>
#include <cmath>

namespace {
const int SampleRate = 16000;
const int MaximumBytes = SampleRate * 2 * 30;
int environmentMs(const char *name, int fallback, int minimum, int maximum)
{
    bool ok = false;
    const int value = environmentValue(name).toInt(&ok);
    return ok ? qBound(minimum, value, maximum) : fallback;
}
}

LaptopSpeechRecognizer::LaptopSpeechRecognizer(QObject *parent) : QObject(parent)
{
    m_network = new QNetworkAccessManager(this);
    m_startTimer = new QTimer(this);
    m_recordTimer = new QTimer(this);
    m_killTimer = new QTimer(this);
    m_uploadTimer = new QTimer(this);
    for (QTimer *timer : {m_startTimer, m_recordTimer, m_killTimer, m_uploadTimer})
        timer->setSingleShot(true);
    connect(m_startTimer, &QTimer::timeout, this, [this]() {
        if (m_phase == Starting)
            endCapture(FailedCapture, localized(
                QStringLiteral("Chưa nhận được âm thanh từ microphone. Kiểm tra arecord và PULSE_SOURCE."),
                QStringLiteral("No microphone audio arrived. Check arecord and PULSE_SOURCE.")));
    });
    connect(m_recordTimer, &QTimer::timeout, this, &LaptopSpeechRecognizer::stop);
    connect(m_killTimer, &QTimer::timeout, this, [this]() {
        if (m_capture && m_capture->state() != QProcess::NotRunning) {
            qWarning() << "[speech" << m_sessionId << "] arecord did not stop; killing child";
            m_capture->kill();
        }
    });
    connect(m_uploadTimer, &QTimer::timeout, this, [this]() {
        if (m_phase == Uploading)
            finishError(localized(QStringLiteral("Laptop không trả lời kịp thời. Kiểm tra API và kết nối mạng."),
                                  QStringLiteral("Laptop request timed out. Check the API and network connection.")));
    });
}

LaptopSpeechRecognizer::~LaptopSpeechRecognizer()
{
    m_startTimer->stop();
    m_recordTimer->stop();
    m_killTimer->stop();
    clearReply();
    if (m_capture) {
        disconnect(m_capture, nullptr, this, nullptr);
        // QProcess owns and reaps the child. No shell or detached recorder survives.
        if (m_capture->state() != QProcess::NotRunning) {
            m_capture->kill();
            // Shutdown only: reap the killed child before QProcess destruction.
            m_capture->waitForFinished(1000);
        }
    }
}

bool LaptopSpeechRecognizer::isListening() const { return m_phase == Recording; }
bool LaptopSpeechRecognizer::isBusy() const
{
    return m_phase == Starting || m_phase == Stopping || m_phase == Uploading || m_phase == Cancelling;
}
bool LaptopSpeechRecognizer::isCancellable() const
{
    return m_phase == Starting || m_phase == Recording || m_phase == Uploading;
}

QString LaptopSpeechRecognizer::localized(const QString &vi, const QString &en) const
{
    return m_language == QStringLiteral("en") ? en : vi;
}

void LaptopSpeechRecognizer::setPhase(Phase phase)
{
    if (m_phase == phase) return;
    const bool wasBusy = isBusy();
    const bool wasListening = isListening();
    const bool wasCancellable = isCancellable();
    m_phase = phase;
    const char *names[] = {"Idle", "Starting", "Recording", "Stopping", "Uploading", "Cancelling"};
    qInfo() << "[speech" << m_sessionId << "]" << names[int(phase)];
    if (wasListening != isListening()) emit listeningChanged();
    if (wasBusy != isBusy()) emit busyChanged();
    if (wasCancellable != isCancellable()) emit cancellableChanged();
}

void LaptopSpeechRecognizer::start(const QString &language)
{
    if (m_phase != Idle || m_completing || m_capture || m_reply) return;
    ++m_sessionId;
    m_language = language == QStringLiteral("en") ? QStringLiteral("en") : QStringLiteral("vi");
    m_pcm.clear();
    m_captureStderr.clear();
    m_pendingError.clear();
    m_captureEnd = NoEnd;
    m_startTimeoutMs = environmentMs("SPEECH_START_TIMEOUT_MS", 8000, 50, 30000);
    m_uploadTimeoutMs = environmentMs("SPEECH_UPLOAD_TIMEOUT_MS", 120000, 50, 300000);
    m_url = QUrl(environmentValue("SPEECH_API_URL").trimmed());
    if (!m_url.isValid() || m_url.host().isEmpty()
        || (m_url.scheme() != QStringLiteral("http") && m_url.scheme() != QStringLiteral("https"))) {
        finishError(QStringLiteral("Configure SPEECH_API_URL as a plain http:// or https:// laptop /transcribe URL."));
        return;
    }
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("arecord"));
    if (executable.isEmpty()) {
        finishError(localized(QStringLiteral("Không tìm thấy arecord. Cài bằng: sudo apt install alsa-utils"),
                              QStringLiteral("arecord is missing. Install it with: sudo apt install alsa-utils")));
        return;
    }
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QString requested = environmentValue("ROBOT_MIC_DEVICE").trimmed();
    if (requested.isEmpty()) requested = environmentValue("PULSE_SOURCE").trimmed();
    if (!requested.isEmpty()) env.insert(QStringLiteral("PULSE_SOURCE"), requested);
    QProcess *process = new QProcess(this);
    m_capture = process;
    process->setProcessEnvironment(env);
    process->setProcessChannelMode(QProcess::SeparateChannels);
    const quint64 id = m_sessionId;
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process, id]() {
        if (m_capture == process && id == m_sessionId) readAudio();
    });
    connect(process, &QProcess::readyReadStandardError, this, [this, process, id]() {
        if (m_capture == process && id == m_sessionId) readCaptureError();
    });
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, id](int, QProcess::ExitStatus) { captureFinished(process, id); });
    connect(process, &QProcess::errorOccurred, this, [this, process, id](QProcess::ProcessError code) {
        if (m_capture != process || id != m_sessionId) return;
        if (code == QProcess::FailedToStart) {
            const QString detail = process->errorString();
            m_startTimer->stop();
            m_killTimer->stop();
            disconnect(process, nullptr, this, nullptr);
            m_capture = nullptr;
            process->deleteLater();
            if (m_captureEnd == DiscardCapture) finishCancelled();
            else finishError(QStringLiteral("Could not launch arecord: %1").arg(detail));
        } else if (code != QProcess::Crashed && m_captureEnd == NoEnd) {
            endCapture(FailedCapture, QStringLiteral("arecord error: %1").arg(process->errorString()));
        }
        // Crashed is followed by finished(); an intentional stop can cause it too.
    });
    m_startClock.start();
    setPhase(Starting);
    if (m_phase != Starting || m_capture != process) return;
    emit statusChanged(localized(QStringLiteral("Đang mở microphone. Có thể nhấn Hủy để dừng."),
                                 QStringLiteral("Opening microphone. Press Cancel to stop.")));
    if (m_phase != Starting || m_capture != process) return;
    qInfo() << "[speech" << id << "] Starting arecord; PULSE_SOURCE:"
            << (requested.isEmpty() ? QStringLiteral("(PulseAudio default)") : requested);
    m_startTimer->start(m_startTimeoutMs);
    process->start(executable, {QStringLiteral("-q"), QStringLiteral("-D"), QStringLiteral("pulse"),
        QStringLiteral("-t"), QStringLiteral("raw"), QStringLiteral("-f"), QStringLiteral("S16_LE"),
        QStringLiteral("-r"), QStringLiteral("16000"), QStringLiteral("-c"), QStringLiteral("1")});
}

void LaptopSpeechRecognizer::readCaptureError()
{
    if (!m_capture || !m_capture->isOpen()) return;
    m_captureStderr.append(m_capture->readAllStandardError());
    if (m_captureStderr.size() > 2048) m_captureStderr = m_captureStderr.right(2048);
}

void LaptopSpeechRecognizer::readAudio()
{
    if (!m_capture || !m_capture->isOpen()) return;
    const QByteArray chunk = m_capture->readAllStandardOutput();
    if (m_captureEnd == DiscardCapture || m_captureEnd == FailedCapture) return;
    m_pcm.append(chunk.left(qMax(0, MaximumBytes - m_pcm.size())));
    if (m_phase == Starting && m_pcm.size() >= 2) {
        m_startTimer->stop();
        m_recordClock.start();
        setPhase(Recording);
        if (m_phase != Recording) return;
        qInfo() << "[speech" << m_sessionId << "] First PCM after" << m_startClock.elapsed() << "ms; 16000 Hz";
        emit statusChanged(localized(
            QStringLiteral("Đang ghi âm. Nói câu hỏi, sau đó nhấn microphone lần nữa để gửi."),
            QStringLiteral("Recording. Speak, then tap the microphone again to submit.")));
        if (m_phase == Recording) m_recordTimer->start(30000);
    }
    if (!m_finishingCapture && m_phase == Recording && m_pcm.size() >= MaximumBytes) stop();
}

void LaptopSpeechRecognizer::endCapture(CaptureEnd action, const QString &message)
{
    if (!m_capture) {
        if (action == DiscardCapture) finishCancelled();
        else finishError(message.isEmpty() ? QStringLiteral("No microphone process is running.") : message);
        return;
    }
    if (m_captureEnd != NoEnd) return;
    m_captureEnd = action;
    m_pendingError = message;
    m_startTimer->stop();
    m_recordTimer->stop();
    setPhase(action == DiscardCapture ? Cancelling : Stopping);
    if (action == SendCapture)
        emit statusChanged(localized(QStringLiteral("Đang hoàn tất bản ghi..."), QStringLiteral("Finishing recording...")));
    QProcess *process = m_capture;
    const quint64 id = m_sessionId;
    if (process->state() != QProcess::NotRunning) {
        process->terminate();
        m_killTimer->start(750);
    } else {
        // FailedToStart/finished may already be pending; pointer/id guards avoid duplicates.
        QTimer::singleShot(0, this, [this, process, id]() { captureFinished(process, id); });
    }
}

void LaptopSpeechRecognizer::stop()
{
    if (m_phase != Recording) return;
    qInfo() << "[speech" << m_sessionId << "] UI accepted stop request";
    endCapture(SendCapture);
}

void LaptopSpeechRecognizer::cancel()
{
    if (!isCancellable()) return;
    qInfo() << "[speech" << m_sessionId << "] UI accepted cancel request";
    if (m_phase == Uploading) {
        clearReply();
        finishCancelled();
    } else {
        endCapture(DiscardCapture);
    }
}

QString LaptopSpeechRecognizer::captureDetail(const QString &message) const
{
    const QString detail = QString::fromLocal8Bit(m_captureStderr).trimmed();
    return detail.isEmpty() ? message : message + QStringLiteral("\n") + detail.left(1000);
}

void LaptopSpeechRecognizer::captureFinished(QProcess *process, quint64 id)
{
    if (m_capture != process || id != m_sessionId || m_finishingCapture) return;
    m_finishingCapture = true;
    readCaptureError();
    readAudio();
    m_finishingCapture = false;
    m_startTimer->stop();
    m_recordTimer->stop();
    m_killTimer->stop();
    const CaptureEnd action = m_captureEnd;
    const int exitCode = process->exitCode();
    disconnect(process, nullptr, this, nullptr);
    m_capture = nullptr;
    process->deleteLater();
    if (action == DiscardCapture) {
        finishCancelled();
    } else if (action == FailedCapture) {
        finishError(captureDetail(m_pendingError));
    } else if (action == SendCapture) {
        if (m_pcm.size() % 2) m_pcm.chop(1);
        reportCaptureStatistics();
        if (m_pcm.size() < SampleRate / 2) {
            finishError(localized(QStringLiteral("Bản ghi quá ngắn. Đợi Đang ghi âm rồi nói câu hỏi."),
                                  QStringLiteral("Recording too short. Wait for Recording, then speak.")));
        } else {
            upload();
        }
    } else {
        finishError(captureDetail(localized(
            QStringLiteral("arecord đã dừng ngoài dự kiến (mã %1). Kiểm tra microphone và PulseAudio.").arg(exitCode),
            QStringLiteral("arecord stopped unexpectedly (code %1). Check the microphone and PulseAudio.").arg(exitCode))));
    }
}

QByteArray LaptopSpeechRecognizer::waveData() const
{
    QByteArray wav;
    QDataStream out(&wav, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::LittleEndian);
    out.writeRawData("RIFF", 4);
    out << quint32(36 + m_pcm.size());
    out.writeRawData("WAVEfmt ", 8);
    out << quint32(16) << quint16(1) << quint16(1) << quint32(SampleRate)
        << quint32(SampleRate * 2) << quint16(2) << quint16(16);
    out.writeRawData("data", 4);
    out << quint32(m_pcm.size());
    out.writeRawData(m_pcm.constData(), m_pcm.size());
    return wav;
}

void LaptopSpeechRecognizer::reportCaptureStatistics() const
{
    int peak = 0;
    double energy = 0;
    const int samples = m_pcm.size() / 2;
    const auto *bytes = reinterpret_cast<const unsigned char *>(m_pcm.constData());
    for (int index = 0; index < samples; ++index) {
        int value = int(bytes[index * 2]) | (int(bytes[index * 2 + 1]) << 8);
        if (value >= 32768) value -= 65536;
        peak = qMax(peak, value < 0 ? -value : value);
        energy += double(value) * value;
    }
    qInfo() << "[speech" << m_sessionId << "] Captured" << m_pcm.size()
            << "bytes; audio seconds:" << double(samples) / SampleRate
            << "wall ms:" << (m_recordClock.isValid() ? m_recordClock.elapsed() : 0)
            << "peak:" << peak << "RMS:" << (samples ? std::sqrt(energy / samples) : 0);
}

void LaptopSpeechRecognizer::upload()
{
    const QByteArray wav = waveData();
    m_pcm.clear();
    QUrl url(m_url);
    QUrlQuery query(url);
    query.removeAllQueryItems(QStringLiteral("language"));
    query.addQueryItem(QStringLiteral("language"), m_language);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("audio/wav"));
    setPhase(Uploading);
    if (m_phase != Uploading) return;
    emit statusChanged(localized(QStringLiteral("Đang nhận dạng giọng nói trên laptop..."),
                                 QStringLiteral("Transcribing speech on the laptop...")));
    if (m_phase != Uploading) return;
    QNetworkReply *reply = m_network->post(request, wav);
    m_reply = reply;
    const quint64 id = m_sessionId;
    qInfo() << "[speech" << id << "] Uploading WAV to laptop:" << wav.size() << "bytes";
    connect(reply, &QNetworkReply::finished, this, [this, reply, id]() {
        if (m_reply != reply || id != m_sessionId) return;
        m_uploadTimer->stop();
        const QByteArray data = reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool failed = reply->error() != QNetworkReply::NoError || status >= 400;
        const QString networkError = reply->errorString();
        m_reply = nullptr;
        reply->deleteLater();
        QJsonParseError parseError;
        const QJsonDocument json = QJsonDocument::fromJson(data, &parseError);
        if (failed) {
            QString detail = json.object().value(QStringLiteral("detail")).toString();
            if (detail.isEmpty()) detail = networkError;
            finishError(QStringLiteral("Laptop speech error: %1").arg(detail.left(1000)));
            return;
        }
        if (parseError.error != QJsonParseError::NoError || !json.isObject()) {
            finishError(QStringLiteral("The laptop returned invalid speech JSON."));
            return;
        }
        const QString text = json.object().value(QStringLiteral("text")).toString().trimmed();
        if (text.isEmpty()) {
            finishError(localized(QStringLiteral("Laptop không nhận ra lời nói. Thử ghi lại câu hỏi."),
                                  QStringLiteral("The laptop returned no recognized speech. Try recording again.")));
            return;
        }
        m_completing = true;
        setPhase(Idle);
        qInfo().noquote() << "[speech" << id << "] Whisper transcript:" << text;
        emit transcriptReady(text);
        m_completing = false;
    });
    m_uploadTimer->start(m_uploadTimeoutMs);
}

void LaptopSpeechRecognizer::clearReply()
{
    m_uploadTimer->stop();
    if (!m_reply) return;
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    disconnect(reply, nullptr, this, nullptr);
    reply->abort();
    reply->deleteLater();
}

void LaptopSpeechRecognizer::finishError(const QString &message)
{
    clearReply();
    m_pcm.clear();
    m_completing = true;
    setPhase(Idle);
    qWarning().noquote() << "[speech" << m_sessionId << "] ERROR:" << message;
    emit error(message);
    m_completing = false;
}

void LaptopSpeechRecognizer::finishCancelled()
{
    m_pcm.clear();
    m_completing = true;
    emit statusChanged(localized(QStringLiteral("Đã hủy ghi âm."), QStringLiteral("Speech request cancelled.")));
    setPhase(Idle);
    m_completing = false;
}
#endif
