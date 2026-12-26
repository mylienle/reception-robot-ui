#pragma once

#include <QByteArray>
#include <QImage>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QUrl>

class QNetworkReply;

// Shows the camera of the robot. The address is the page the Admin GUI opens; the picture comes from
// a motion JPEG stream, from a single picture that is asked for again, or from the first image of a
// web page.
class CameraFeed final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool available READ available NOTIFY frameChanged)
    Q_PROPERTY(QString imageId READ imageId NOTIFY frameChanged)
    Q_PROPERTY(QString address READ address WRITE setAddress NOTIFY addressChanged)

public:
    explicit CameraFeed(QObject *parent = nullptr);

    bool active() const;
    void setActive(bool active);
    bool available() const;
    QString imageId() const;
    QImage image() const;
    QString address() const;
    void setAddress(const QString &address);

signals:
    void activeChanged();
    void frameChanged();
    void addressChanged();

private:
    void request(const QUrl &url);
    void stopRequest();
    void readData();
    void finished();
    void showFrame(const QByteArray &jpeg);
    void lose();

    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
    QTimer m_next;    // the next request
    QTimer m_silence; // no picture for too long
    QByteArray m_buffer;
    QString m_address;
    QUrl m_pictureUrl; // found on the web page
    QImage m_image;
    int m_revision = 0;
    bool m_active = false;
};
