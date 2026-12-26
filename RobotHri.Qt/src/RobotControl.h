#pragma once

#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>

class RobotService;

// Commands for robot_manager.py on the robot: start and stop, scan a new map, delete a map.
class RobotControl final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY stateChanged)
    Q_PROPERTY(QString runningMap READ runningMap NOTIFY stateChanged)
    Q_PROPERTY(QString message READ message NOTIFY stateChanged)
    Q_PROPERTY(QStringList maps READ maps NOTIFY stateChanged)
    Q_PROPERTY(QString chosenMap READ chosenMap NOTIFY stateChanged)
    Q_PROPERTY(bool canStart READ canStart NOTIFY stateChanged)
    Q_PROPERTY(bool canStop READ canStop NOTIFY stateChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY stateChanged)
    Q_PROPERTY(bool canSaveScan READ canSaveScan NOTIFY stateChanged)
    Q_PROPERTY(bool scanSaved READ scanSaved NOTIFY stateChanged)
    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(bool resultOk READ resultOk NOTIFY resultChanged)
    Q_PROPERTY(QString scanImageId READ scanImageId NOTIFY scanChanged)
    Q_PROPERTY(int scanWidth READ scanWidth NOTIFY scanChanged)
    Q_PROPERTY(int scanHeight READ scanHeight NOTIFY scanChanged)
    Q_PROPERTY(bool scanPoseKnown READ scanPoseKnown NOTIFY scanPoseChanged)
    Q_PROPERTY(double scanRobotX READ scanRobotX NOTIFY scanPoseChanged)
    Q_PROPERTY(double scanRobotY READ scanRobotY NOTIFY scanPoseChanged)
    Q_PROPERTY(double scanRobotHeading READ scanRobotHeading NOTIFY scanPoseChanged)
    Q_PROPERTY(bool manual READ manual WRITE setManual NOTIFY manualChanged)
    Q_PROPERTY(int homeAngle READ homeAngle NOTIFY homeAngleChanged)
    Q_PROPERTY(QString logFolder READ logFolder CONSTANT)

public:
    explicit RobotControl(RobotService *service, QObject *parent = nullptr);

    QString state() const;
    QString mode() const;
    QString runningMap() const;
    QString message() const;
    QStringList maps() const;
    QString chosenMap() const;
    bool canStart() const;
    bool canStop() const;
    bool scanning() const;
    bool canSaveScan() const;
    bool scanSaved() const;
    QString result() const;
    bool resultOk() const;
    QString scanImageId() const;
    QImage scanImage() const;
    int scanWidth() const;
    int scanHeight() const;
    bool scanPoseKnown() const;
    double scanRobotX() const;
    double scanRobotY() const;
    double scanRobotHeading() const;
    bool manual() const;
    void setManual(bool manual);
    int homeAngle() const;
    QString logFolder() const;

    Q_INVOKABLE void chooseMap(const QString &name);
    Q_INVOKABLE bool canDelete(const QString &name) const;
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void startScan();
    // Returns the text key of the problem with the name, or an empty string when it was sent.
    Q_INVOKABLE QString saveScan(const QString &name);
    Q_INVOKABLE void deleteMap(const QString &name);
    Q_INVOKABLE void clearResult();

signals:
    void stateChanged();
    void resultChanged();
    void scanChanged();
    void scanPoseChanged();
    void manualChanged();
    void homeAngleChanged();

private:
    // A save or delete that was sent and has no answer yet.
    struct Request
    {
        QString map;
        qint64 sentAt = 0;
    };

    bool send(const QJsonObject &command);
    void readState();
    void readScan(const QJsonObject &message);
    void readScanPose(const QJsonObject &message);
    QJsonObject takeAnswer(Request *request, const QString &field) const;
    void setResult(const QString &text, bool ok);

    RobotService *m_service;
    QJsonObject m_state;
    QStringList m_maps;
    QTimer m_waiting; // runs from a command until the robot reports a new state
    Request m_save;
    Request m_delete;
    bool m_scanSaved = false;
    QString m_result;
    bool m_resultOk = true;
    QImage m_scan;
    int m_scanRevision = 0;
    double m_scanResolution = 0;
    QPointF m_scanOrigin;
    bool m_scanPoseKnown = false;
    QPointF m_scanPose;
    double m_scanHeading = 0;
};
