#include "TripLog.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QTextStream>

#include <algorithm>
#include <cmath>

namespace
{
constexpr double NextPointDistance = 0.3; // metres
// The position is never quite still, so smaller steps do not count as driven.
constexpr double SmallestStep = 0.05; // metres
constexpr int MaximumReports = 500;
// The robot sends its position twice a second.
constexpr double SilenceSeconds = 3;
constexpr int ChartPoints = 300;
constexpr double SpeedSeconds = 1; // the speed is measured over this time
constexpr double PathTolerance = 0.5; // map pixels
constexpr double TravelledStep = 2; // map pixels
constexpr double SecondsPerDay = 24 * 60 * 60;
const QString RowTimeFormat = QStringLiteral("HH:mm:ss.zzz");

// Limits of the report; the Admin GUI measures the errors but does not rate them.
// trip_rating_help in the language files names the same numbers.
constexpr double GoodAverageError = 0.10; // metres
constexpr double FairAverageError = 0.25;
constexpr double GoodMaximumError = 0.30;
constexpr double FairMaximumError = 0.60;
constexpr double GoodDetour = 1.10; // driven / planned
constexpr double FairDetour = 1.30;
constexpr double GoodHeadingError = 10; // degrees
constexpr double FairHeadingError = 20;

// Also used by TripReportCard.qml.
enum Rating
{
    NotRated = -1,
    Good,
    Fair,
    Poor
};

double distanceBetween(const QPointF &a, const QPointF &b) { return std::hypot(a.x() - b.x(), a.y() - b.y()); }
QString reportsPath() { return TripLog::folder() + QStringLiteral("/trips.jsonl"); }

// A row of the CSV file of a trip.
struct Sample
{
    double seconds; // since the start of the trip
    QPointF position;
    QPointF planned;
    double error;
};

QVector<Sample> readRows(const QVariantMap &report)
{
    const QString name = report.value(QStringLiteral("file")).toString();
    QFile file(TripLog::folder() + QLatin1Char('/') + name);
    if (name.isEmpty() || !file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return {};
    }

    QVector<Sample> samples;
    const QTime start = QTime::fromString(report.value(QStringLiteral("startTime")).toString(), RowTimeFormat);
    while (!file.atEnd())
    {
        const QList<QByteArray> cells = file.readLine().trimmed().split(',');
        const QTime time = QTime::fromString(QString::fromLatin1(cells.first()), RowTimeFormat);
        if (cells.size() != 6 || !time.isValid())
        {
            continue; // the title and the summary
        }
        double seconds = start.msecsTo(time) / 1000.0;
        if (seconds < 0)
        {
            seconds += SecondsPerDay; // the trip went past midnight
        }
        samples.append({seconds, QPointF(cells.at(1).toDouble(), cells.at(2).toDouble()),
                        QPointF(cells.at(3).toDouble(), cells.at(4).toDouble()), cells.at(5).toDouble()});
    }
    return samples;
}

// Adds a map pixel to a planned path, and drops the point before it when a straight line passes it.
void appendPlanned(QVector<QPointF> &path, const QPointF &point)
{
    if (path.size() >= 2)
    {
        const QPointF from = path.at(path.size() - 2);
        const QPointF along = point - from;
        const double lengthSquared = QPointF::dotProduct(along, along);
        const double t = lengthSquared > 0 ? QPointF::dotProduct(path.last() - from, along) / lengthSquared : 0;
        if (distanceBetween(path.last(), from + along * qBound(0.0, t, 1.0)) < PathTolerance)
        {
            path.last() = point;
            return;
        }
    }
    path.append(point);
}
}

QString TripLog::folder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
}

void TripLog::start(const RobotMap &map, const QString &place, const QVector<QPointF> &plan)
{
    m_map = map;
    m_place = place;
    m_plan = plan;
    m_segment = 0;
    m_rows.clear();
    m_startedAt = QDateTime::currentDateTime();
    m_duration.start();
    m_outages.clear();
    m_lastHeard = 0;
    m_disconnectedAt = -1;
    m_drivenMetres = 0;
    m_manualDrive = false;
}

double TripLog::elapsedSeconds() const { return m_duration.elapsed() / 1000.0; }

void TripLog::noteSilence()
{
    const double now = elapsedSeconds();
    if (m_disconnectedAt < 0 && now - m_lastHeard > SilenceSeconds)
    {
        m_outages.append({m_lastHeard, now, false});
    }
    m_lastHeard = now;
}

void TripLog::setConnected(bool connected)
{
    if (m_plan.isEmpty() || connected == (m_disconnectedAt < 0))
    {
        return;
    }

    if (connected)
    {
        m_lastHeard = elapsedSeconds();
        m_outages.append({m_disconnectedAt, m_lastHeard, true});
        m_disconnectedAt = -1;
    }
    else
    {
        noteSilence();
        m_disconnectedAt = m_lastHeard;
    }
}

void TripLog::addPosition(const QPointF &actual)
{
    if (m_plan.size() < 2)
    {
        return;
    }

    noteSilence();
    if (m_rows.isEmpty())
    {
        m_lastCounted = actual;
    }
    const double step = distanceBetween(actual, m_lastCounted);
    if (step >= SmallestStep)
    {
        m_drivenMetres += step;
        m_lastCounted = actual;
    }

    const QPointF from = m_plan.at(m_segment);
    const QPointF to = m_plan.at(m_segment + 1);
    const QPointF along = to - from;
    const double lengthSquared = QPointF::dotProduct(along, along);
    const double t = lengthSquared > 0 ? QPointF::dotProduct(actual - from, along) / lengthSquared : 1;

    Row row;
    row.time = QDateTime::currentDateTime().toString(RowTimeFormat);
    row.actual = actual;
    row.planned = from + along * qBound(0.0, t, 1.0);
    row.error = distanceBetween(actual, row.planned);
    m_rows.append(row);

    const bool close = distanceBetween(actual, to) < NextPointDistance;
    if ((t >= 1 || close) && m_segment + 2 < m_plan.size())
    {
        ++m_segment;
    }
}

void TripLog::noteManualDrive() { m_manualDrive = true; }

QJsonObject TripLog::finish(bool arrived, double headingError)
{
    if (m_plan.isEmpty())
    {
        return {};
    }

    double plannedMetres = 0;
    for (int i = 1; i < m_plan.size(); ++i)
    {
        plannedMetres += distanceBetween(m_plan.at(i - 1), m_plan.at(i));
    }
    const double seconds = elapsedSeconds();
    setConnected(true); // ends an outage that is still going on
    noteSilence();
    QJsonArray outages;
    for (const Outage &outage : m_outages)
    {
        outages.append(QJsonObject{{QStringLiteral("from"), outage.from},
                                   {QStringLiteral("to"), outage.to},
                                   {QStringLiteral("disconnected"), outage.disconnected}});
    }
    QString file;

    QJsonArray checks;
    int worst = Good;
    const auto check = [&checks, &worst](const char *key, const QString &value, double measured, double good, double fair) {
        const int rating = measured <= good ? Good : measured <= fair ? Fair : Poor;
        worst = std::max(worst, rating);
        checks.append(QJsonObject{{QStringLiteral("key"), QLatin1String(key)},
                                  {QStringLiteral("value"), value},
                                  {QStringLiteral("rating"), rating}});
    };

    if (!m_rows.isEmpty())
    {
        double sum = 0;
        double maximum = 0;
        for (const Row &row : m_rows)
        {
            sum += row.error;
            maximum = std::max(maximum, row.error);
        }
        const double average = sum / m_rows.size();
        file = writeRows(average, maximum);

        check("trip_average_error", QString::number(average, 'f', 2) + QStringLiteral(" m"), average, GoodAverageError, FairAverageError);
        check("trip_maximum_error", QString::number(maximum, 'f', 2) + QStringLiteral(" m"), maximum, GoodMaximumError, FairMaximumError);
        if (arrived && plannedMetres >= 1)
        {
            check("trip_distance",
                  QStringLiteral("%1 / %2 m").arg(m_drivenMetres, 0, 'f', 1).arg(plannedMetres, 0, 'f', 1),
                  m_drivenMetres / plannedMetres, GoodDetour, FairDetour);
        }
        if (arrived && headingError >= 0)
        {
            check("trip_heading_error", QString::number(headingError, 'f', 0) + QStringLiteral("\u00B0"),
                  headingError, GoodHeadingError, FairHeadingError);
        }
    }

    QJsonArray plan;
    for (const QPointF &point : m_plan)
    {
        plan.append(QJsonArray{point.x(), point.y()});
    }
    const QString mapFile = m_map.save(folder() + QLatin1Char('/') + m_map.name());
    const QJsonObject report{
        {QStringLiteral("map"), m_map.name()},
        {QStringLiteral("mapFile"), mapFile.isEmpty() ? QString() : m_map.name() + QLatin1Char('/') + mapFile},
        {QStringLiteral("plan"), plan},
        {QStringLiteral("place"), m_place},
        {QStringLiteral("startedAt"), m_startedAt.toString(QStringLiteral("dd/MM/yyyy HH:mm"))},
        {QStringLiteral("startTime"), m_startedAt.toString(RowTimeFormat)},
        {QStringLiteral("file"), file},
        {QStringLiteral("outages"), outages},
        {QStringLiteral("arrived"), arrived},
        {QStringLiteral("manual"), m_manualDrive},
        {QStringLiteral("seconds"), qRound(seconds)},
        {QStringLiteral("speed"), seconds > 0 ? m_drivenMetres / seconds : 0},
        {QStringLiteral("rating"), arrived && !checks.isEmpty() ? worst : NotRated},
        {QStringLiteral("checks"), checks}};
    m_plan.clear();
    m_rows.clear();

    QFile reportsFile(reportsPath());
    if (!QDir().mkpath(folder()) || !reportsFile.open(QIODevice::Append)
        || reportsFile.write(QJsonDocument(report).toJson(QJsonDocument::Compact) + '\n') < 0)
    {
        qWarning("Cannot write the trip report %s", qPrintable(reportsFile.fileName()));
    }
    return report;
}

QVariantList TripLog::readReports()
{
    QVariantList reports;
    QFile file(reportsPath());
    if (file.open(QIODevice::ReadOnly))
    {
        const QList<QByteArray> lines = file.readAll().split('\n');
        for (int i = lines.size() - 1; i >= 0 && reports.size() < MaximumReports; --i)
        {
            const QJsonObject report = QJsonDocument::fromJson(lines.at(i)).object();
            if (!report.isEmpty())
            {
                reports.append(report.toVariantMap());
            }
        }
    }
    return reports;
}

QVariantMap TripLog::readSamples(const QVariantMap &report)
{
    const QVector<Sample> samples = readRows(report);
    if (samples.isEmpty())
    {
        return {};
    }

    QVariantList errors;
    QVariantList speeds;
    const int step = samples.size() / ChartPoints + 1;
    int before = 0;
    for (int first = 0; first < samples.size(); first += step)
    {
        // The largest error of every step, so no peak is left out.
        const int end = std::min(first + step, int(samples.size()));
        const auto worst = std::max_element(samples.constBegin() + first, samples.constBegin() + end,
                                            [](const Sample &a, const Sample &b) { return a.error < b.error; });
        errors.append(QPointF(worst->seconds, worst->error));

        const Sample &last = samples.at(end - 1);
        while (last.seconds - samples.at(before + 1 < end ? before + 1 : before).seconds >= SpeedSeconds)
        {
            ++before;
        }
        const double seconds = last.seconds - samples.at(before).seconds;
        if (seconds >= SpeedSeconds)
        {
            speeds.append(QPointF(last.seconds, distanceBetween(last.position, samples.at(before).position) / seconds));
        }
    }
    return {{QStringLiteral("errors"), errors},
            {QStringLiteral("speeds"), speeds},
            {QStringLiteral("limit"), GoodMaximumError}};
}

QVariantMap TripLog::readJourney(const QVariantMap &report)
{
    // Reports of older versions have no map file and no plan. The app has the maps of B1 and B2,
    // and the rows have the planned positions.
    const QString name = report.value(QStringLiteral("map")).toString();
    const QString mapFile = report.value(QStringLiteral("mapFile")).toString();
    const RobotMap map = !mapFile.isEmpty() ? RobotMap::fromFile(folder() + QLatin1Char('/') + mapFile)
        : RobotMap::isBundled(name)         ? RobotMap::bundled(name)
                                            : RobotMap();
    const QVector<Sample> samples = readRows(report);
    const QVariantList plan = report.value(QStringLiteral("plan")).toList();
    if (!map.isValid() || (samples.isEmpty() && plan.isEmpty()))
    {
        return {};
    }

    QVector<QPointF> planned;
    for (const QVariant &value : plan)
    {
        const QVariantList point = value.toList();
        planned.append(map.toPixel(QPointF(point.value(0).toDouble(), point.value(1).toDouble())));
    }
    QVector<QPointF> travelled;
    for (const Sample &sample : samples)
    {
        const QPointF position = map.toPixel(sample.position);
        if (travelled.isEmpty() || distanceBetween(travelled.last(), position) > TravelledStep)
        {
            travelled.append(position);
        }
        if (plan.isEmpty())
        {
            appendPlanned(planned, map.toPixel(sample.planned));
        }
    }
    const auto list = [](const QVector<QPointF> &path) {
        QVariantList result;
        for (const QPointF &point : path)
        {
            result.append(point);
        }
        return result;
    };
    return {{QStringLiteral("source"), !mapFile.isEmpty() ? QStringLiteral("trip/") + mapFile
                                 : name == QStringLiteral("B2_map") ? QStringLiteral("b2") : QStringLiteral("b1")},
            {QStringLiteral("width"), map.image().width()},
            {QStringLiteral("height"), map.image().height()},
            {QStringLiteral("points"), map.shownPoints()},
            {QStringLiteral("plannedPath"), list(planned)},
            {QStringLiteral("travelledPath"), list(travelled)}};
}

QString TripLog::writeRows(double averageError, double maximumError) const
{
    const QString name = m_map.name() + QDateTime::currentDateTime().toString(QStringLiteral("/dd-MM-yyyy_HH-mm-ss"))
        + QStringLiteral(".csv");
    QFile file(folder() + QLatin1Char('/') + name);
    if (!QDir().mkpath(folder() + QLatin1Char('/') + m_map.name()) || !file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        qWarning("Cannot write the trip log %s", qPrintable(file.fileName()));
        return {};
    }

    const auto number = [](double value) { return QString::number(value, 'f', 3); };
    QTextStream stream(&file);
    stream << "time,actual_x,actual_y,plan_x,plan_y,error_m\n";
    for (const Row &row : m_rows)
    {
        stream << row.time << ',' << number(row.actual.x()) << ',' << number(row.actual.y()) << ','
               << number(row.planned.x()) << ',' << number(row.planned.y()) << ',' << number(row.error) << '\n';
    }
    stream << "\nAvg error: " << number(averageError) << "m | Max error: " << number(maximumError) << "m\n";
    return name;
}
