#include "GeminiQnaService.h"
#include "Environment.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSet>
#include <QUrlQuery>

#include <algorithm>

namespace
{
QString excerpt(const QString &text, int maxLength = 520)
{
    const QString oneLine = text.simplified();
    return oneLine.size() <= maxLength ? oneLine : oneLine.left(maxLength).trimmed() + QStringLiteral("…");
}

QString localized(const QString &language, const QString &vietnamese, const QString &english)
{
    return language == QStringLiteral("vi") ? vietnamese : english;
}
}

GeminiQnaService::GeminiQnaService(QObject *parent)
    : QObject(parent),
      m_network(new QNetworkAccessManager(this))
{
    loadCorpus();
}

void GeminiQnaService::ask(const QString &question, const QString &language)
{
    const QString cleanedQuestion = question.trimmed();
    if (cleanedQuestion.isEmpty())
    {
        emit answerReady(fallbackMessage(language));
        return;
    }

    const QList<Chunk> contexts = retrieve(cleanedQuestion);
    const QString apiKey = environmentValue("GEMINI_API_KEY");
    if (apiKey.isEmpty())
    {
        emit answerReady(localAnswer(contexts, language));
        return;
    }

    if (m_reply != nullptr)
    {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    const QString configuredModel = environmentValue("GEMINI_MODEL");
    const QString model = configuredModel.isEmpty()
        ? QStringLiteral("gemini-2.0-flash")
        : configuredModel;
    QUrl url(QStringLiteral("https://generativelanguage.googleapis.com/v1beta/models/%1:generateContent").arg(model));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("key"), apiKey);
    url.setQuery(query);

    QJsonArray parts;
    parts.append(QJsonObject{{QStringLiteral("text"), buildPrompt(cleanedQuestion, language, contexts)}});
    QJsonObject userMessage;
    userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
    userMessage.insert(QStringLiteral("parts"), parts);
    QJsonArray contents;
    contents.append(userMessage);
    QJsonObject generationConfig;
    generationConfig.insert(QStringLiteral("temperature"), 0.3);
    QJsonObject payload;
    payload.insert(QStringLiteral("contents"), contents);
    payload.insert(QStringLiteral("generationConfig"), generationConfig);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    m_reply = m_network->post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    connect(m_reply, &QNetworkReply::finished, this, [this, language, contexts]() {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        if (reply == nullptr)
        {
            return;
        }

        const QByteArray body = reply->readAll();
        const bool requestFailed = reply->error() != QNetworkReply::NoError
            || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() >= 400;
        reply->deleteLater();

        if (requestFailed)
        {
            emit answerReady(localAnswer(contexts, language));
            return;
        }

        const QJsonDocument document = QJsonDocument::fromJson(body);
        const QJsonArray candidates = document.object().value(QStringLiteral("candidates")).toArray();
        if (!candidates.isEmpty())
        {
            const QJsonArray parts = candidates.first().toObject()
                .value(QStringLiteral("content")).toObject()
                .value(QStringLiteral("parts")).toArray();
            if (!parts.isEmpty())
            {
                const QString answer = parts.first().toObject().value(QStringLiteral("text")).toString().trimmed();
                if (!answer.isEmpty())
                {
                    emit answerReady(answer);
                    return;
                }
            }
        }

        emit answerReady(localAnswer(contexts, language));
    });
}

void GeminiQnaService::loadCorpus()
{
    const QStringList sources{
        QStringLiteral(":/rag/langgraph_rag_corpus.json"),
        QStringLiteral(":/rag/hcmut_seed.json")
    };
    for (const QString &source : sources)
    {
        QFile file(source);
        if (!file.open(QIODevice::ReadOnly))
        {
            continue;
        }

        const QJsonArray entries = QJsonDocument::fromJson(file.readAll()).array();
        for (const QJsonValue &value : entries)
        {
            const QJsonObject object = value.toObject();
            const QString content = object.value(QStringLiteral("content")).toString();
            if (content.trimmed().isEmpty())
            {
                continue;
            }

            m_chunks.append({
                object.value(QStringLiteral("title")).toString(),
                object.value(QStringLiteral("sourceUrl")).toString(),
                content,
                tokenize(content)
            });
        }
    }
}

QList<GeminiQnaService::Chunk> GeminiQnaService::retrieve(const QString &question) const
{
    const QStringList questionTokens = tokenize(question);
    QSet<QString> queryTokens;
    for (const QString &token : questionTokens)
    {
        queryTokens.insert(token);
    }
    QList<QPair<int, Chunk>> ranked;
    for (const Chunk &chunk : m_chunks)
    {
        int score = 0;
        for (const QString &token : chunk.tokens)
        {
            if (queryTokens.contains(token))
            {
                ++score;
            }
        }
        if (score > 0)
        {
            ranked.append(qMakePair(score, chunk));
        }
    }

    std::sort(ranked.begin(), ranked.end(), [](const QPair<int, Chunk> &left, const QPair<int, Chunk> &right) {
        return left.first > right.first;
    });

    QList<Chunk> result;
    for (int index = 0; index < ranked.size() && index < 3; ++index)
    {
        result.append(ranked.at(index).second);
    }
    return result;
}

QString GeminiQnaService::localAnswer(const QList<Chunk> &contexts, const QString &language) const
{
    if (contexts.isEmpty())
    {
        return fallbackMessage(language);
    }

    QString answer = localized(language,
        QStringLiteral("Tôi đang trả lời từ dữ liệu cục bộ của robot:\n\n"),
        QStringLiteral("Here is information from the robot's local data:\n\n"));
    for (const Chunk &chunk : contexts)
    {
        answer += QStringLiteral("• %1\n%2\n").arg(chunk.title, excerpt(chunk.content));
        if (!chunk.sourceUrl.isEmpty())
        {
            answer += chunk.sourceUrl + QLatin1Char('\n');
        }
        answer += QLatin1Char('\n');
    }
    return answer.trimmed();
}

QString GeminiQnaService::buildPrompt(const QString &question, const QString &language, const QList<Chunk> &contexts) const
{
    QString context;
    for (const Chunk &chunk : contexts)
    {
        context += QStringLiteral("Source: %1\nTitle: %2\nContent: %3\n\n")
            .arg(chunk.sourceUrl, chunk.title, excerpt(chunk.content, 900));
    }
    const QString languageInstruction = language == QStringLiteral("vi")
        ? QStringLiteral("Always answer in concise, friendly Vietnamese.")
        : QStringLiteral("Always answer in concise, friendly English.");
    return QStringLiteral("You are AIko, a receptionist assistant for HCMUT/FabLab visitors. %1 "
                          "Use the local context for factual claims. If no context is relevant, say so clearly. "
                          "Question: %2\n\nLocal context:\n%3")
        .arg(languageInstruction, question, context);
}

QString GeminiQnaService::fallbackMessage(const QString &language) const
{
    return localized(language,
        QStringLiteral("Tôi chưa tìm được thông tin phù hợp. Bạn hãy hỏi cụ thể hơn hoặc cấu hình GEMINI_API_KEY để dùng Gemini."),
        QStringLiteral("I could not find matching local information. Please ask more specifically or configure GEMINI_API_KEY to use Gemini."));
}

QStringList GeminiQnaService::tokenize(const QString &text)
{
    static const QRegularExpression tokenExpression(QStringLiteral("[\\p{L}\\p{N}_]+"));
    QStringList tokens;
    QSet<QString> unique;
    const auto matches = tokenExpression.globalMatch(text.toLower());
    auto iterator = matches;
    while (iterator.hasNext())
    {
        const QString token = iterator.next().captured();
        if (token.size() > 1 && !unique.contains(token))
        {
            unique.insert(token);
            tokens.append(token);
        }
    }
    return tokens;
}
