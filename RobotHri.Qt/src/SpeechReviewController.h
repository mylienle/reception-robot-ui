#pragma once

#include <QObject>
#include <QElapsedTimer>
#include <QString>

class QTimer;

// Holds a transcript for an inactivity review period. Confirmation only emits
// a signal; transport and question answering belong to a later integration.
class SpeechReviewController final : public QObject
{
    Q_OBJECT
public:
    explicit SpeechReviewController(QObject *parent = nullptr, int inactivityMs = 10000);

    QString transcript() const { return m_transcript; }
    bool isActive() const { return m_active; }
    int secondsRemaining() const { return m_secondsRemaining; }
    bool isPaused() const { return m_paused; }
    QString confirmedQuestion() const { return m_confirmedQuestion; }

public slots:
    void begin(const QString &text);
    void setTranscript(const QString &text);
    void noteActivity();
    void setPaused(bool paused);
    void confirm();
    void cancel();
    void clear();

signals:
    void transcriptChanged();
    void changed();
    void questionConfirmed(const QString &question);

private:
    void restartDeadline();
    void tick();
    int roundedSeconds(qint64 remainingMs) const;

    QTimer *m_timer = nullptr;
    QElapsedTimer m_activityClock;
    QString m_transcript;
    QString m_confirmedQuestion;
    int m_inactivityMs = 10000;
    int m_secondsRemaining = 0;
    bool m_active = false;
    bool m_paused = false;
};
