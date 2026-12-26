#include "SpeechReviewController.h"

#include <QTimer>

SpeechReviewController::SpeechReviewController(QObject *parent, int inactivityMs)
    : QObject(parent), m_timer(new QTimer(this)), m_inactivityMs(qMax(1, inactivityMs))
{
    m_timer->setSingleShot(true);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &SpeechReviewController::tick);
}

int SpeechReviewController::roundedSeconds(qint64 remainingMs) const
{
    return int(qMax(qint64(0), (remainingMs + 999) / 1000));
}

void SpeechReviewController::restartDeadline()
{
    m_timer->stop();
    if (!m_active || m_transcript.trimmed().isEmpty()) {
        m_activityClock.invalidate();
        m_secondsRemaining = 0;
        return;
    }
    m_activityClock.start();
    m_secondsRemaining = roundedSeconds(m_inactivityMs);
    if (!m_paused) m_timer->start(qMin(100, m_inactivityMs));
}

void SpeechReviewController::begin(const QString &text)
{
    const bool textChanged = m_transcript != text;
    m_transcript = text;
    m_confirmedQuestion.clear();
    m_active = true;
    m_paused = false;
    restartDeadline();
    if (textChanged) emit transcriptChanged();
    emit changed();
}

void SpeechReviewController::setTranscript(const QString &text)
{
    if (!m_active) return;
    const bool textChanged = m_transcript != text;
    m_transcript = text;
    restartDeadline();
    if (textChanged) emit transcriptChanged();
    emit changed();
}

void SpeechReviewController::noteActivity()
{
    if (!m_active) return;
    restartDeadline();
    emit changed();
}

void SpeechReviewController::setPaused(bool paused)
{
    if (!m_active || m_paused == paused) return;
    if (paused) {
        if (m_activityClock.isValid() && !m_transcript.trimmed().isEmpty())
            m_secondsRemaining = roundedSeconds(qMax(qint64(0), qint64(m_inactivityMs) - m_activityClock.elapsed()));
        m_paused = true;
        m_timer->stop();
    } else {
        m_paused = false;
        restartDeadline();
    }
    emit changed();
}

void SpeechReviewController::tick()
{
    if (!m_active || m_paused || !m_activityClock.isValid()
        || m_transcript.trimmed().isEmpty()) return;
    const qint64 remainingMs = qint64(m_inactivityMs) - m_activityClock.elapsed();
    if (remainingMs <= 0) {
        confirm();
        return;
    }
    const int seconds = roundedSeconds(remainingMs);
    const bool displayChanged = seconds != m_secondsRemaining;
    m_secondsRemaining = seconds;
    // Check the monotonic deadline even when a timer event arrives early.
    m_timer->start(int(qMin(qint64(100), remainingMs)));
    if (displayChanged) emit changed();
}

void SpeechReviewController::confirm()
{
    if (!m_active) return;
    const QString question = m_transcript.trimmed();
    if (question.isEmpty()) return;
    const bool textChanged = question != m_transcript;
    m_timer->stop();
    m_activityClock.invalidate();
    m_transcript = question;
    m_confirmedQuestion = question;
    m_active = false;
    m_paused = false;
    m_secondsRemaining = 0;
    // All state is terminal before notifying callers, including reentrant slots.
    if (textChanged) emit transcriptChanged();
    emit changed();
    emit questionConfirmed(question);
}

void SpeechReviewController::cancel()
{
    clear();
}

void SpeechReviewController::clear()
{
    const bool textChanged = !m_transcript.isEmpty();
    const bool stateChanged = m_active || m_paused || m_secondsRemaining != 0
        || !m_confirmedQuestion.isEmpty();
    m_timer->stop();
    m_activityClock.invalidate();
    m_transcript.clear();
    m_confirmedQuestion.clear();
    m_active = false;
    m_paused = false;
    m_secondsRemaining = 0;
    if (textChanged) emit transcriptChanged();
    if (stateChanged) emit changed();
}
