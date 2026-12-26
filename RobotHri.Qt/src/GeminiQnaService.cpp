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
#include <QJsonParseError>
#include <QTimer>
#include <QUrl>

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
      m_network(new QNetworkAccessManager(this)),
      m_timeout(new QTimer(this))
{
    m_timeout->setSingleShot(true);
    m_timeout->setTimerType(Qt::PreciseTimer);
    connect(m_timeout, &QTimer::timeout, this, [this]() {
        if (!m_reply || !m_remote) return;
        const QString language = m_requestLanguage;
        cancel();
        emit error(localized(language,
            QStringLiteral("API hỏi đáp trên laptop trả lời quá lâu. Bạn có thể thử gửi lại."),
            QStringLiteral("The laptop Q&A request timed out. You can try sending it again.")));
    });
    loadCorpus();
}

GeminiQnaService::~GeminiQnaService()
{
    cancel();
}

void GeminiQnaService::cancel()
{
    ++m_requestId;
    m_timeout->stop();
    m_remote = false;
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    if (!reply) return;
    disconnect(reply, nullptr, this, nullptr);
    reply->abort();
    reply->deleteLater();
}

void GeminiQnaService::askRemote(const QString &question, const QString &language)
{
    // A new request replaces the previous one, including validation failures.
    cancel();
    const QString cleanedQuestion = question.trimmed();
    if (cleanedQuestion.isEmpty() || cleanedQuestion.size() > 2000) {
        emit error(localized(language,
            QStringLiteral("Câu hỏi phải có nội dung và dài tối đa 2000 ký tự."),
            QStringLiteral("Enter a question containing at most 2000 characters.")));
        return;
    }
    if (language != QStringLiteral("vi") && language != QStringLiteral("en")) {
        emit error(QStringLiteral("Q&A language must be vi or en."));
        return;
    }
    const QUrl url(environmentValue("RAG_API_URL").trimmed());
    if (!url.isValid() || url.host().isEmpty()
        || (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))) {
        emit error(localized(language,
            QStringLiteral("Chưa cấu hình RAG_API_URL hợp lệ cho API hỏi đáp trên laptop."),
            QStringLiteral("Configure RAG_API_URL with the laptop Q&A http:// or https:// endpoint.")));
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json; charset=utf-8"));
    request.setRawHeader("Accept", "application/json");
    const QJsonObject payload{{QStringLiteral("question"), cleanedQuestion},
                              {QStringLiteral("language"), language}};
    const quint64 id = m_requestId;
    QNetworkReply *reply = m_network->post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    m_reply = reply;
    m_remote = true;
    m_requestLanguage = language;
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, language]() {
        if (m_reply != reply || id != m_requestId) return;
        m_timeout->stop();
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool failed = reply->error() != QNetworkReply::NoError || status < 200 || status >= 300;
        const QString networkError = reply->errorString();
        m_reply = nullptr;
        m_remote = false;
        reply->deleteLater();

        QJsonParseError parseError;
        const QJsonDocument json = QJsonDocument::fromJson(body, &parseError);
        if (failed) {
            QString detail = json.object().value(QStringLiteral("detail")).toString().trimmed();
            if (detail.isEmpty()) detail = networkError;
            const QString prefix = status > 0
                ? localized(language, QStringLiteral("Lỗi API hỏi đáp (HTTP %1): "),
                            QStringLiteral("Q&A API error (HTTP %1): ")).arg(status)
                : localized(language, QStringLiteral("Không thể kết nối API hỏi đáp: "),
                            QStringLiteral("Could not connect to the Q&A API: "));
            emit error(prefix + detail.left(500));
            return;
        }
        if (parseError.error != QJsonParseError::NoError || !json.isObject()) {
            emit error(localized(language,
                QStringLiteral("API hỏi đáp trả về dữ liệu JSON không hợp lệ."),
                QStringLiteral("The Q&A API returned invalid JSON.")));
            return;
        }
        const QJsonValue answerValue = json.object().value(QStringLiteral("answer"));
        const QString answer = answerValue.toString().trimmed();
        if (!answerValue.isString() || answer.isEmpty()) {
            emit error(localized(language,
                QStringLiteral("API hỏi đáp không trả về câu trả lời. Bạn có thể thử gửi lại."),
                QStringLiteral("The Q&A API returned no answer. You can try sending it again.")));
            return;
        }
        emit answerReady(answer);
    });
    bool validTimeout = false;
    const int configuredTimeout = environmentValue("RAG_REQUEST_TIMEOUT_MS").toInt(&validTimeout);
    m_timeout->start(validTimeout ? qBound(100, configuredTimeout, 300000) : 120000);
}

void GeminiQnaService::ask(const QString &question, const QString &language)
{
    cancel();
    const QString cleanedQuestion = question.trimmed();
    if (cleanedQuestion.isEmpty()) {
        emit answerReady(fallbackMessage(language));
        return;
    }
    if (!environmentValue("RAG_API_URL").isEmpty()) {
        askRemote(cleanedQuestion, language);
        return;
    }

    const QList<Chunk> contexts = retrieve(cleanedQuestion);
    const QString apiKey = environmentValue("GEMINI_API_KEY");
    if (apiKey.isEmpty()) {
        emit answerReady(localAnswer(contexts, language));
        return;
    }

    const QString configuredModel = environmentValue("GEMINI_MODEL");
    const QString model = configuredModel.isEmpty()
        ? QStringLiteral("gemini-2.0-flash") : configuredModel;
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
    QNetworkReply *reply = m_network->post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    const quint64 id = m_requestId;
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, language, contexts]() {
        if (m_reply != reply || id != m_requestId) return;
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        const bool requestFailed = reply->error() != QNetworkReply::NoError
            || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() >= 400;
        m_reply = nullptr;
        reply->deleteLater();
        if (requestFailed) {
            emit answerReady(localAnswer(contexts, language));
            return;
        }
        const QJsonDocument document = QJsonDocument::fromJson(body);
        const QJsonArray candidates = document.object().value(QStringLiteral("candidates")).toArray();
        if (!candidates.isEmpty()) {
            const QJsonArray parts = candidates.first().toObject()
                .value(QStringLiteral("content")).toObject().value(QStringLiteral("parts")).toArray();
            if (!parts.isEmpty()) {
                const QString answer = parts.first().toObject().value(QStringLiteral("text")).toString().trimmed();
                if (!answer.isEmpty()) {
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
