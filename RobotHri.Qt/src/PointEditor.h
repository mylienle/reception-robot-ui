#pragma once

#include "RobotMap.h"

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QStringList>
#include <QVariantList>

class RobotService;

// Edits the stops and path points of the shown map. The result is a waypoint file on this device
// with the same format as the Admin GUI (click_tool.py).
class PointEditor final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString mapName READ mapName NOTIFY opened)
    Q_PROPERTY(QString imageId READ imageId NOTIFY opened)
    Q_PROPERTY(int mapWidth READ mapWidth NOTIFY opened)
    Q_PROPERTY(int mapHeight READ mapHeight NOTIFY opened)
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QString selected READ selected NOTIFY selectedChanged)
    Q_PROPERTY(QVariantList points READ points NOTIFY pointsChanged)
    Q_PROPERTY(QVariantList links READ links NOTIFY pointsChanged)
    Q_PROPERTY(bool changed READ changed NOTIFY pointsChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY pointsChanged)

public:
    explicit PointEditor(RobotService *service, QObject *parent = nullptr);

    QString mapName() const;
    QString imageId() const;
    QImage image() const;
    int mapWidth() const;
    int mapHeight() const;
    QString tool() const;
    void setTool(const QString &tool);
    QString selected() const;
    QVariantList points() const;
    QVariantList links() const;
    bool changed() const;
    bool canUndo() const;

    // Text key of the reason the points cannot be edited now, or an empty string.
    Q_INVOKABLE QString problem() const;
    Q_INVOKABLE bool open();
    // A tap on the map with the current tool; radius is the reach of the finger in map pixels.
    Q_INVOKABLE void tap(double x, double y, double radius);
    // Makes the robot face this map position at a stop.
    Q_INVOKABLE void aim(const QString &stop, double x, double y);
    Q_INVOKABLE QString suggestedStopName() const;
    // Text key of the problem with the name, or an empty string when the stop was added.
    Q_INVOKABLE QString addStop(const QString &name);
    Q_INVOKABLE void undo();
    // Things to tell the user before saving.
    Q_INVOKABLE QStringList warnings() const;
    Q_INVOKABLE bool save();

signals:
    void opened();
    void toolChanged();
    void selectedChanged();
    void pointsChanged();
    void stopNameNeeded();

private:
    struct Data
    {
        QStringList waypoints;
        QStringList goals;
        QHash<QString, QPointF> positions;
        QHash<QString, QStringList> links;
        QHash<QString, double> headings;
        QStringList hidden;
        QStringList excluded;
    };

    QString pointAt(const QPointF &position, double radius) const;
    void select(const QString &name);
    void rememberForUndo();
    void removePoint(const QString &name);
    void toggleLink(const QString &from, const QString &to);
    QByteArray toJson() const;

    RobotService *m_service;
    RobotMap m_map;
    int m_revision = 0;
    QString m_tool = QStringLiteral("stop");
    QString m_selected;
    QPointF m_newStop;
    Data m_data;
    QVector<Data> m_undo;
    QJsonObject m_file; // keeps keys the editor does not know
};
