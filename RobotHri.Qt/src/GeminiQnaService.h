#pragma once

#include <QObject>
#include <QList>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

class GeminiQnaService final : public QObject
{
    Q_OBJECT

public:
    explicit GeminiQnaService(QObject *parent = nullptr);
    ~GeminiQnaService() override;

    void ask(const QString &question, const QString &language);
    void askRemote(const QString &question, const QString &language);
    void cancel();
    bool isBusy() const { return m_reply != nullptr; }

signals:
    void answerReady(const QString &answer);
    void error(const QString &message);

private:
    struct Chunk
    {
        QString title;
        QString sourceUrl;
        QString content;
        QStringList tokens;
    };

    void loadCorpus();
    QList<Chunk> retrieve(const QString &question) const;
    QString localAnswer(const QList<Chunk> &contexts, const QString &language) const;
    QString buildPrompt(const QString &question, const QString &language, const QList<Chunk> &contexts) const;
    QString fallbackMessage(const QString &language) const;
    static QStringList tokenize(const QString &text);

    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_timeout = nullptr;
    quint64 m_requestId = 0;
    bool m_remote = false;
    QString m_requestLanguage;
    QList<Chunk> m_chunks;
};
