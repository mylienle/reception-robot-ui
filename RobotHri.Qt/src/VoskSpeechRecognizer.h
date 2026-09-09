#pragma once

#include <QObject>
#include <QString>

#ifdef ROBOT_HRI_HAS_VOSK
class QAudioInput;
class QIODevice;
struct VoskModel;
struct VoskRecognizer;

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

private:
    void processAudio();
    void releaseRecognizer();

    QAudioInput *m_audio = nullptr;
    QIODevice *m_device = nullptr;
    VoskModel *m_model = nullptr;
    VoskRecognizer *m_recognizer = nullptr;
    bool m_listening = false;
};
#endif
