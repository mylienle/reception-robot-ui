#include "CameraFeed.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSettings>

namespace
{
constexpr auto DefaultAddress = "http://10.177.199.230:5000"; // as in RECEPTION_ADMIN_GUI
constexpr int RetryMs = 5000;
constexpr int PictureIntervalMs = 500;
constexpr int SilenceMs = 10000;
constexpr int MaxBuffer = 8 * 1024 * 1024;
}

CameraFeed::CameraFeed(QObject *parent)
    : QObject(parent)
{
    m_address = QSettings().value(QStringLiteral("cameraAddress"), QString::fromLatin1(DefaultAddress)).toString();
    m_next.setSingleShot(true);
    connect(&m_next, &QTimer::timeout, this, [this]() {
        request(m_pictureUrl.isEmpty() ? QUrl::fromUserInput(m_address) : m_pictureUrl);
    });
    m_silence.setSingleShot(true);
    m_silence.setInterval(SilenceMs);
    connect(&m_silence, &QTimer::timeout, this, &CameraFeed::lose);
}

bool CameraFeed::active() const { return m_active; }
bool CameraFeed::available() const { return !m_image.isNull(); }
QString CameraFeed::imageId() const { return QStringLiteral("camera/%1").arg(m_revision); }
QImage CameraFeed::image() const { return m_image; }
QString CameraFeed::address() const { return m_address; }

void CameraFeed::setActive(bool active)
{
    if (m_active == active)
    {
        return;
    }
    m_active = active;
    emit activeChanged();
    stopRequest();
    m_image = QImage();
    m_pictureUrl.clear();
    emit frameChanged();
    if (m_active)
    {
        m_next.start(0);
    }
}

void CameraFeed::setAddress(const QString &address)
{
    const QString cleaned = address.trimmed();
    if (m_address == cleaned)
    {
        return;
    }
    m_address = cleaned;
    QSettings().setValue(QStringLiteral("cameraAddress"), cleaned);
    emit addressChanged();
    if (m_active)
    {
        setActive(false);
        setActive(true);
    }
}

void CameraFeed::request(const QUrl &url)
{
    stopRequest();
    m_buffer.clear();
    if (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))
    {
        return;
    }
    m_reply = m_network.get(QNetworkRequest(url));
    connect(m_reply, &QNetworkReply::readyRead, this, &CameraFeed::readData);
    connect(m_reply, &QNetworkReply::finished, this, &CameraFeed::finished);
    m_silence.start();
}

void CameraFeed::stopRequest()
{
    m_next.stop();
    m_silence.stop();
    if (m_reply != nullptr)
    {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void CameraFeed::readData()
{
    m_buffer += m_reply->readAll();
    const QString type = m_reply->header(QNetworkRequest::ContentTypeHeader).toString();
    if (type.startsWith(QStringLiteral("multipart/")))
    {
        // Show only the newest complete picture; older ones are late already.
        const int end = static_cast<int>(m_buffer.lastIndexOf("\xFF\xD9"));
        const int start = end < 0 ? -1 : static_cast<int>(m_buffer.lastIndexOf("\xFF\xD8\xFF", end));
        if (start >= 0)
        {
            showFrame(m_buffer.mid(start, end + 2 - start));
            m_buffer.remove(0, end + 2);
        }
    }
    if (m_buffer.size() > MaxBuffer)
    {
        lose();
    }
}

void CameraFeed::finished()
{
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();
    const QString type = reply->header(QNetworkRequest::ContentTypeHeader).toString();
    const bool ok = reply->error() == QNetworkReply::NoError;

    if (ok && type.startsWith(QStringLiteral("image/")))
    {
        showFrame(m_buffer);
        m_next.start(PictureIntervalMs);
        return;
    }
    if (ok && type.startsWith(QStringLiteral("text/html")) && m_pictureUrl.isEmpty())
    {
        static const QRegularExpression picture(QStringLiteral("<img[^>]*\\ssrc\\s*=\\s*[\"']([^\"']+)[\"']"),
                                                QRegularExpression::CaseInsensitiveOption);
        const QString source = picture.match(QString::fromUtf8(m_buffer)).captured(1);
        const QUrl url = reply->url().resolved(QUrl(source));
        if (!source.isEmpty() && url.host() == reply->url().host())
        {
            m_pictureUrl = url;
            m_next.start(0);
            return;
        }
    }
    lose();
}

void CameraFeed::showFrame(const QByteArray &jpeg)
{
    const QImage image = QImage::fromData(jpeg);
    if (!image.isNull())
    {
        m_image = image;
        ++m_revision;
        m_silence.start();
        emit frameChanged();
    }
}

// Forget the picture instead of showing an old one as if it were live.
void CameraFeed::lose()
{
    stopRequest();
    m_pictureUrl.clear();
    if (!m_image.isNull())
    {
        m_image = QImage();
        emit frameChanged();
    }
    m_next.start(RetryMs);
}
