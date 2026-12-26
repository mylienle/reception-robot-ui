#pragma once
#include <QObject>
#include <QByteArray>
#include <QString>
#ifdef ROBOT_HRI_HAS_REMOTE_SPEECH
#include <QElapsedTimer>
#include <QUrl>
class QNetworkAccessManager;
class QNetworkReply;
class QProcess;
class QTimer;

// Signal-driven capture: the native audio backend runs in an arecord child.
class LaptopSpeechRecognizer final : public QObject
{
    Q_OBJECT
public:
    explicit LaptopSpeechRecognizer(QObject *parent = nullptr);
    ~LaptopSpeechRecognizer() override;
    bool isListening() const;
    bool isBusy() const;
    bool isCancellable() const;
    void start(const QString &language);
    void stop();
    void cancel();
signals:
    void transcriptReady(const QString &text);
    void error(const QString &message);
    void listeningChanged();
    void busyChanged();
    void cancellableChanged();
    void statusChanged(const QString &message);
private:
    enum Phase { Idle, Starting, Recording, Stopping, Uploading, Cancelling };
    enum CaptureEnd { NoEnd, SendCapture, DiscardCapture, FailedCapture };
    void setPhase(Phase phase);
    void readAudio();
    void readCaptureError();
    void endCapture(CaptureEnd action, const QString &message = QString());
    void captureFinished(QProcess *process, quint64 id);
    void upload();
    void finishError(const QString &message);
    void finishCancelled();
    void clearReply();
    void reportCaptureStatistics() const;
    QByteArray waveData() const;
    QString captureDetail(const QString &message) const;
    QString localized(const QString &vi, const QString &en) const;
    QProcess *m_capture = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_startTimer = nullptr;
    QTimer *m_recordTimer = nullptr;
    QTimer *m_killTimer = nullptr;
    QTimer *m_uploadTimer = nullptr;
    QByteArray m_pcm;
    QByteArray m_captureStderr;
    QUrl m_url;
    QString m_language;
    QString m_pendingError;
    QElapsedTimer m_startClock;
    QElapsedTimer m_recordClock;
    quint64 m_sessionId = 0;
    int m_startTimeoutMs = 8000;
    int m_uploadTimeoutMs = 120000;
    Phase m_phase = Idle;
    CaptureEnd m_captureEnd = NoEnd;
    bool m_completing = false;
    bool m_finishingCapture = false;
};
#endif
