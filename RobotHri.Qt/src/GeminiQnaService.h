#pragma once

#include <QObject>
#include <QList>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

class GeminiQnaService final : public QObject
{
    Q_OBJECT

public:
    explicit GeminiQnaService(QObject *parent = nullptr);

    void ask(const QString &question, const QString &language);

signals:
    void answerReady(const QString &answer);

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
    QList<Chunk> m_chunks;
};
