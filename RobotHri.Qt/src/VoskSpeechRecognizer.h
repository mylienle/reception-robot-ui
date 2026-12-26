#pragma once
#include <QObject>
#include <QString>
#ifdef ROBOT_HRI_HAS_VOSK
#include <QThread>
#include <QStringList>
class QAudioInput;
class QIODevice;
struct VoskModel;
struct VoskRecognizer;

// All audio objects and Vosk calls belong to this object's worker thread.
class VoskSpeechWorker final : public QObject
{
    Q_OBJECT
public:
    ~VoskSpeechWorker() override;
public slots:
    void start(const QString &language);
    void stop();
signals:
    void transcriptReady(const QString &text);
    void error(const QString &message);
    void stopped();
private:
    void processAudio();
    bool acceptAudio(const QByteArray &audio);
    void appendResult(const char *json);
    void releaseSession();
    void fail(const QString &message);
    QAudioInput *m_audio = nullptr;
    QIODevice *m_device = nullptr;
    VoskModel *m_model = nullptr;
    VoskRecognizer *m_recognizer = nullptr;
    QString m_modelPath;
    QStringList m_segments;
};

class VoskSpeechRecognizer final : public QObject
{
    Q_OBJECT
public:
    explicit VoskSpeechRecognizer(QObject *parent = nullptr);
    ~VoskSpeechRecognizer() override;
    bool isListening() const;
    void start(const QString &language);
    void stop();
signals:
    void transcriptReady(const QString &text);
    void error(const QString &message);
    void listeningChanged();
    void startRequested(const QString &language);
    void stopRequested();
private:
    QThread m_thread;
    VoskSpeechWorker *m_worker = nullptr;
    bool m_listening = false;
    bool m_stopping = false;
};
#endif
