#include "TelemetryController.hpp"
#include "Mocks/MockReadings.hpp"
#include "QObjectControllers/NameLookup.hpp"
#include <QFile>
#include <QTextStream>
#include <QVariantMap>
#include <cmath>

TelemetryController::TelemetryController(QueryHandler& queryHandler, QObject* parent)
    : QObject(parent)
    , m_queryHandler(queryHandler)
{
    refresh();
}

QVariantList TelemetryController::sensors() const
{
    return m_sensors;
}

QVariantList TelemetryController::runs() const
{
    return m_runs;
}

QVariantMap TelemetryController::selectedRunDetails() const
{
    return m_selectedRunDetails;
}

QVariantList TelemetryController::runEngineers() const
{
    return m_runEngineers;
}

QVariantList TelemetryController::telemetryReadings() const
{
    return m_telemetryReadings;
}

QVariantMap TelemetryController::sensorStatistics() const
{
    return m_sensorStatistics;
}

QVariantList TelemetryController::trackPerformanceResults() const
{
    return m_trackPerformanceResults;
}

QVariantMap TelemetryController::sensorWindowStats() const
{
    return m_sensorWindowStats;
}

QString TelemetryController::trackPerformanceStatus() const
{
    return m_trackPerformanceStatus;
}

QString TelemetryController::windowStatsStatus() const
{
    return m_windowStatsStatus;
}

QString TelemetryController::statusMessage() const
{
    return m_statusMessage;
}

void TelemetryController::refresh()
{
    setSensors(m_queryHandler.getAllSensors());
    setRuns(m_queryHandler.getAllRuns());
}

void TelemetryController::refreshRunsForSession(int sessionId)
{
    if(sessionId <= 0)
    {
        setRuns(m_queryHandler.getAllRuns());
        return;
    }
    setRuns(m_queryHandler.getRunsBySession(sessionId));
}

bool TelemetryController::addSensor(const QString& name, const QString& unit)
{
    if(name.trimmed().isEmpty() || unit.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Name and unit required"));
        return false;
    }

    const int newId = m_queryHandler.addSensor(
        name.trimmed().toStdString(),
        unit.trimmed().toStdString());

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Could not add %1. That name may already exist.").arg(name.trimmed()));
        return false;
    }
    setSensors(m_queryHandler.getAllSensors());
    setStatusMessage(QStringLiteral("Added sensor %1 (%2)").arg(name.trimmed(), unit.trimmed()));
    return true;
}

bool TelemetryController::removeSensor(int sensorId)
{
    const QString sensorName = nameOr(nameForId(m_sensors, sensorId), QStringLiteral("that sensor"));
    if(sensorId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a sensor"));
        return false;
    }
    if(!m_queryHandler.deleteSensor(sensorId))
    {
        setStatusMessage(QStringLiteral("Cannot delete %1 — remove its readings first, or it does not exist").arg(sensorName));
        return false;
    }
    setSensors(m_queryHandler.getAllSensors());
    setStatusMessage(QStringLiteral("Deleted sensor %1").arg(sensorName));
    return true;
}

int TelemetryController::startTelemetryRun(int sessionId, int vehicleId, int driverId)
{
    if(sessionId <= 0 || vehicleId <= 0 || driverId <= 0)
    {
        setStatusMessage(QStringLiteral("Choose a session in the bar, plus a driver and a car"));
        return -1;
    }

    const int newId = m_queryHandler.startTelemetryRun(sessionId, vehicleId, driverId);

    if(newId < 0)
    {
        setStatusMessage(QStringLiteral("Failed to start telemetry run"));
        return -1;
    }
    setRuns(m_queryHandler.getAllRuns());
    setStatusMessage(QStringLiteral("Started %1")
                         .arg(nameOr(nameForId(m_runs, newId, QStringLiteral("label")), QStringLiteral("the run"))));
    return newId;
}

bool TelemetryController::removeRun(int runId)
{
    const QString label = nameOr(nameForId(m_runs, runId, QStringLiteral("label")), QStringLiteral("that run"));
    if(!m_queryHandler.deleteRun(runId))
    {
        setStatusMessage(QStringLiteral("Could not delete %1").arg(label));
        return false;
    }

    const bool wasLoaded = m_selectedRunDetails.value(QStringLiteral("runId")).toInt() == runId;
    setRuns(m_queryHandler.getAllRuns());

    if(wasLoaded)
    {
        setSelectedRunDetails({});
        setRunEngineers({});
        setTelemetryReadings({});
        setSensorStatistics({});
        setSensorWindowStats({});
    }

    setStatusMessage(QStringLiteral("Deleted %1").arg(label));
    return true;
}

bool TelemetryController::setRunSectors(int runId, double sector1S, double sector2S, double sector3S, double lapTimeS)
{
    if(runId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run first"));
        return false;
    }

    if(std::isnan(sector1S) || std::isnan(sector2S) || std::isnan(sector3S) || std::isnan(lapTimeS)
       || sector1S < 0 || sector2S < 0 || sector3S < 0 || lapTimeS < 0)
    {
        setStatusMessage(QStringLiteral("Sector times and the lap must be zero or more seconds"));
        return false;
    }

    if(!m_queryHandler.setRunSectors(runId, sector1S, sector2S, sector3S, lapTimeS))
    {
        setStatusMessage(QStringLiteral("Could not save sector times for this run"));
        return false;
    }

    if(m_selectedRunDetails.value(QStringLiteral("runId")).toInt() == runId)
    {
        loadRunDetails(runId);
    }
    setStatusMessage(QStringLiteral("Saved sector times and lap"));
    return true;
}

bool TelemetryController::assignEngineerToRun(int runId, int engineerId)
{
    const Engineer engineer = m_queryHandler.getEngineerById(engineerId);
    const QString engineerName = nameOr(
        QString::fromStdString(engineer.firstName + " " + engineer.lastName),
        QStringLiteral("that engineer"));

    if(runId <= 0 || engineerId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run and an engineer"));
        return false;
    }

    if(!m_queryHandler.assignEngineerToRun(runId, engineerId))
    {
        setStatusMessage(QStringLiteral("Could not assign %1 to this run").arg(engineerName));
        return false;
    }

    if(m_selectedRunDetails.value(QStringLiteral("runId")).toInt() == runId)
    {
        loadEngineersForRun(runId);
    }
    setStatusMessage(QStringLiteral("Assigned %1 to this run").arg(engineerName));
    return true;
}

bool TelemetryController::unassignEngineerFromRun(int runId, int engineerId)
{
    const Engineer engineer = m_queryHandler.getEngineerById(engineerId);
    const QString engineerName = nameOr(
        QString::fromStdString(engineer.firstName + " " + engineer.lastName),
        QStringLiteral("that engineer"));

    if(runId <= 0 || engineerId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run and an engineer"));
        return false;
    }
    if(!m_queryHandler.unassignEngineerFromRun(runId, engineerId))
    {
        setStatusMessage(QStringLiteral("Could not remove %1 from this run").arg(engineerName));
        return false;
    }
    if(m_selectedRunDetails.value(QStringLiteral("runId")).toInt() == runId)
    {
        loadEngineersForRun(runId);
    }
    setStatusMessage(QStringLiteral("Removed %1 from this run").arg(engineerName));
    return true;
}

bool TelemetryController::insertMockReadings(int runId)
{
    if(runId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run first"));
        return false;
    }

    std::vector<Sensor> sensors = m_queryHandler.getAllSensors();
    auto hasWaveform = [&sensors](SENSOR waveform) {
        for(const Sensor& sensor : sensors)
        {
            if(MockReadings::waveformFromName(sensor.name) == waveform)
            {
                return true;
            }
        }
        return false;
    };

    if(!hasWaveform(PITOT))
    {
        m_queryHandler.addSensor("pitot", "km/h");
    }
    if(!hasWaveform(ACCEL))
    {
        m_queryHandler.addSensor("accel", "g");
    }
    if(!hasWaveform(TENSO))
    {
        m_queryHandler.addSensor("tenso", "N");
    }
    if(!hasWaveform(IR))
    {
        m_queryHandler.addSensor("ir", "C");
    }

    sensors = m_queryHandler.getAllSensors();
    setSensors(sensors);

    MockReadings mock;
    auto data = mock.prepareMockReadings(sensors);
    for(auto& sensorVec : data)
    {
        for(auto& reading : sensorVec)
        {
            reading.runId = runId;
        }
    }

    m_queryHandler.clearReadingsForRun(runId);
    if(!m_queryHandler.insertMockReadings(data))
    {
        setStatusMessage(QStringLiteral("Could not write sample readings for this run"));
        return false;
    }
    setStatusMessage(QStringLiteral("Replaced this run's readings with sample data (%1 sensors)")
                         .arg(static_cast<int>(sensors.size())));
    return true;
}

bool TelemetryController::importReadingsFromCsv(int runId, const QString& filePath)
{
    if(runId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run first"));
        return false;
    }
    if(filePath.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("CSV path required"));
        return false;
    }

    QFile file(filePath);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        setStatusMessage(QStringLiteral("Cannot open CSV: %1").arg(filePath));
        return false;
    }

    QTextStream in(&file);
    std::vector<SensorReading> readings;
    int lineNo = 0;
    int skipped = 0;

    while(!in.atEnd())
    {
        const QString line = in.readLine().trimmed();
        ++lineNo;
        if(line.isEmpty())
        {
            continue;
        }
        if(lineNo == 1 && line.toLower().contains(QStringLiteral("timestamp")))
        {
            continue;
        }

        const QStringList parts = line.split(QLatin1Char(','));
        if(parts.size() < 3)
        {
            ++skipped;
            continue;
        }

        bool okTs = false;
        bool okVal = false;
        const double timestamp = parts[0].trimmed().toDouble(&okTs);
        const QString sensorName = parts[1].trimmed();
        const double value = parts[2].trimmed().toDouble(&okVal);
        if(!okTs || !okVal || sensorName.isEmpty())
        {
            ++skipped;
            continue;
        }

        int sensorId = m_queryHandler.findSensorIdByName(sensorName.toStdString());
        if(sensorId < 0)
        {
            sensorId = m_queryHandler.addSensor(sensorName.toStdString(), "unit");
            if(sensorId < 0)
            {
                ++skipped;
                continue;
            }
        }

        SensorReading reading;
        reading.readingId = 0;
        reading.runId = runId;
        reading.sensorId = sensorId;
        reading.timestamp = timestamp;
        reading.value = value;
        readings.push_back(reading);
    }

    if(readings.empty())
    {
        setStatusMessage(QStringLiteral("No valid rows in CSV (expected timestamp,sensor_name,value)"));
        return false;
    }

    m_queryHandler.clearReadingsForRun(runId);
    if(!m_queryHandler.insertReadings(readings))
    {
        setStatusMessage(QStringLiteral("Failed to import readings"));
        return false;
    }

    setSensors(m_queryHandler.getAllSensors());
    setStatusMessage(QStringLiteral("Imported %1 readings (%2 rows skipped)")
                         .arg(static_cast<int>(readings.size()))
                         .arg(skipped));
    return true;
}

bool TelemetryController::exportRunToCsv(int runId, const QString& filePath)
{
    if(runId <= 0)
    {
        setStatusMessage(QStringLiteral("Select a run first"));
        return false;
    }
    if(filePath.trimmed().isEmpty())
    {
        setStatusMessage(QStringLiteral("Export path required"));
        return false;
    }

    QFile file(filePath);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        setStatusMessage(QStringLiteral("Cannot write CSV: %1").arg(filePath));
        return false;
    }

    QTextStream out(&file);
    out << "timestamp,sensor_name,value\n";

    int count = 0;
    const std::vector<Sensor> sensors = m_queryHandler.getAllSensors();
    for(const Sensor& sensor : sensors)
    {
        const std::vector<SensorReading> readings = m_queryHandler.getRunTelemetry(runId, sensor.id);
        for(const SensorReading& reading : readings)
        {
            out << reading.timestamp << ','
                << QString::fromStdString(sensor.name) << ','
                << reading.value << '\n';
            ++count;
        }
    }

    setStatusMessage(QStringLiteral("Exported %1 readings").arg(count));
    return true;
}

void TelemetryController::loadRunDetails(int runId)
{
    const RunDetails details = m_queryHandler.getRunDetails(runId);

    if(details.runId <= 0)
    {
        setSelectedRunDetails({});
        setStatusMessage(QStringLiteral("Could not load that run"));
        return;
    }

    setSelectedRunDetails(QVariantMap{
        {QStringLiteral("runId"), details.runId},
        {QStringLiteral("sessionDate"), QString::fromStdString(details.sessionDate)},
        {QStringLiteral("chassisCode"), QString::fromStdString(details.chassisCode)},
        {QStringLiteral("driverFirstName"), QString::fromStdString(details.driverFirstName)},
        {QStringLiteral("driverLastName"), QString::fromStdString(details.driverLastName)},
        {QStringLiteral("sector1S"), details.sector1S},
        {QStringLiteral("sector2S"), details.sector2S},
        {QStringLiteral("sector3S"), details.sector3S},
        {QStringLiteral("lapTimeS"), details.lapTimeS},
    });
}

void TelemetryController::loadEngineersForRun(int runId)
{
    setRunEngineers(m_queryHandler.getEngineersForRun(runId));
}

void TelemetryController::loadRunTelemetry(int runId, int sensorId)
{
    setTelemetryReadings(m_queryHandler.getRunTelemetry(runId, sensorId));
    const QString sensorName = nameOr(nameForId(m_sensors, sensorId), QStringLiteral("that sensor"));
    setStatusMessage(QStringLiteral("Loaded %1 samples for %2")
                         .arg(m_telemetryReadings.size())
                         .arg(sensorName));
}

QVariantList TelemetryController::fetchRunTelemetry(int runId, int sensorId)
{
    QVariantList result;
    const std::vector<SensorReading> readings = m_queryHandler.getRunTelemetry(runId, sensorId);
    result.reserve(static_cast<int>(readings.size()));

    for(const SensorReading& reading : readings)
    {
        result.append(QVariantMap{
            {QStringLiteral("readingId"), reading.readingId},
            {QStringLiteral("runId"), reading.runId},
            {QStringLiteral("sensorId"), reading.sensorId},
            {QStringLiteral("timestamp"), reading.timestamp},
            {QStringLiteral("value"), reading.value},
        });
    }
    return result;
}

void TelemetryController::loadSensorStatistics(int runId, int sensorId)
{
    const QString sensorName = nameOr(nameForId(m_sensors, sensorId), QStringLiteral("that sensor"));
    const SensorStatistics stats = m_queryHandler.getSensorStatistics(runId, sensorId);

    if(stats.runId <= 0)
    {
        setSensorStatistics({});
        setStatusMessage(QStringLiteral("No readings for %1 on this run").arg(sensorName));
        return;
    }

    setSensorStatistics(QVariantMap{
        {QStringLiteral("runId"), stats.runId},
        {QStringLiteral("sensorId"), stats.sensorId},
        {QStringLiteral("maxValue"), stats.maxValue},
        {QStringLiteral("minValue"), stats.minValue},
        {QStringLiteral("avgValue"), stats.avgValue},
    });
    setStatusMessage(QStringLiteral("%1 — min %2, max %3, avg %4")
                         .arg(sensorName)
                         .arg(stats.minValue)
                         .arg(stats.maxValue)
                         .arg(stats.avgValue));
}

void TelemetryController::queryTrackPerformance(const QString& trackName, double maxLapTime)
{
    if(trackName.trimmed().isEmpty())
    {
        setTrackPerformanceResults({});
        setTrackPerformanceStatus(QStringLiteral("Select a track in the bar or in the list"));
        return;
    }

    const std::vector<TrackPerformanceRow> rows =
        m_queryHandler.queryTrackPerformance(trackName.trimmed().toStdString(), maxLapTime);
    setTrackPerformanceResults(rows);
    if(m_trackPerformanceResults.isEmpty())
    {
        setTrackPerformanceStatus(QStringLiteral("No runs faster than %1 s on this track").arg(maxLapTime));
    }
    else
    {
        setTrackPerformanceStatus(QStringLiteral("%1 run(s) — click a row to open Charts").arg(m_trackPerformanceResults.size()));
    }
}

void TelemetryController::getSensorWindowStats(int runId, const QString& sensorName, double t0, double t1)
{
    if(runId <= 0)
    {
        setSensorWindowStats({});
        setWindowStatsStatus(QStringLiteral("Select a run in the bar above"));
        return;
    }

    if(sensorName.trimmed().isEmpty())
    {
        setSensorWindowStats({});
        setWindowStatsStatus(QStringLiteral("Select a sensor"));
        return;
    }

    const SensorWindowStatistics stats =
        m_queryHandler.getSensorWindowStats(runId, sensorName.trimmed().toStdString(), t0, t1);

    if(!stats.hasData)
    {
        setSensorWindowStats({});
        setWindowStatsStatus(QStringLiteral("No samples for %1 between %2 s and %3 s")
                                 .arg(sensorName.trimmed())
                                 .arg(t0)
                                 .arg(t1));
        return;
    }

    setSensorWindowStats(QVariantMap{
        {QStringLiteral("maxValue"), stats.maxValue},
        {QStringLiteral("minValue"), stats.minValue},
        {QStringLiteral("avgValue"), stats.avgValue},
        {QStringLiteral("hasData"), true},
        // Back-compat aliases for older QML bindings
        {QStringLiteral("topSpeed"), stats.maxValue},
        {QStringLiteral("apexSpeed"), stats.minValue},
    });
    setWindowStatsStatus(QStringLiteral("%1 from %2 s to %3 s — max %4 / min %5 / avg %6")
                             .arg(sensorName.trimmed())
                             .arg(t0)
                             .arg(t1)
                             .arg(stats.maxValue, 0, 'f', 2)
                             .arg(stats.minValue, 0, 'f', 2)
                             .arg(stats.avgValue, 0, 'f', 2));
}

void TelemetryController::setStatusMessage(const QString& message)
{
    if(m_statusMessage == message)
    {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void TelemetryController::setTrackPerformanceStatus(const QString& message)
{
    if(m_trackPerformanceStatus == message)
    {
        return;
    }
    m_trackPerformanceStatus = message;
    emit trackPerformanceStatusChanged();
}

void TelemetryController::setWindowStatsStatus(const QString& message)
{
    if(m_windowStatsStatus == message)
    {
        return;
    }
    m_windowStatsStatus = message;
    emit windowStatsStatusChanged();
}

void TelemetryController::setSensors(const std::vector<Sensor>& sensors)
{
    m_sensors.clear();
    m_sensors.reserve(static_cast<int>(sensors.size()));

    for(const Sensor& sensor : sensors)
    {
        m_sensors.append(QVariantMap{
            {QStringLiteral("id"), sensor.id},
            {QStringLiteral("name"), QString::fromStdString(sensor.name)},
            {QStringLiteral("unit"), QString::fromStdString(sensor.unit)},
        });
    }
    emit sensorsChanged();
}

void TelemetryController::setRuns(const std::vector<TelemetryRun>& runs)
{
    m_runs.clear();
    m_runs.reserve(static_cast<int>(runs.size()));

    for(const TelemetryRun& run : runs)
    {
        const QString driver = QString::fromStdString(run.driverName);
        const QString chassis = QString::fromStdString(run.chassisCode);
        const QString label = QStringLiteral("%1 · %2 · %3 s")
                                  .arg(nameOr(driver, QStringLiteral("Unknown driver")),
                                       nameOr(chassis, QStringLiteral("unknown car")),
                                       QString::number(run.lapTimeS, 'f', 3));
        m_runs.append(QVariantMap{
            {QStringLiteral("id"), run.id},
            {QStringLiteral("sessionId"), run.sessionId},
            {QStringLiteral("vehicleId"), run.vehicleId},
            {QStringLiteral("driverId"), run.driverId},
            {QStringLiteral("sector1S"), run.sector1S},
            {QStringLiteral("sector2S"), run.sector2S},
            {QStringLiteral("sector3S"), run.sector3S},
            {QStringLiteral("lapTimeS"), run.lapTimeS},
            {QStringLiteral("chassisCode"), QString::fromStdString(run.chassisCode)},
            {QStringLiteral("driverName"), QString::fromStdString(run.driverName)},
            {QStringLiteral("label"), label},
        });
    }
    emit runsChanged();
}

void TelemetryController::setSelectedRunDetails(const QVariantMap& details)
{
    if(m_selectedRunDetails == details)
    {
        return;
    }
    m_selectedRunDetails = details;
    emit selectedRunDetailsChanged();
}

void TelemetryController::setRunEngineers(const std::vector<Engineer>& engineers)
{
    m_runEngineers.clear();
    m_runEngineers.reserve(static_cast<int>(engineers.size()));

    for(const Engineer& engineer : engineers)
    {
        m_runEngineers.append(QVariantMap{
            {QStringLiteral("id"), engineer.id},
            {QStringLiteral("firstName"), QString::fromStdString(engineer.firstName)},
            {QStringLiteral("lastName"), QString::fromStdString(engineer.lastName)},
            {QStringLiteral("division"), QString::fromStdString(engineer.division)},
        });
    }
    emit runEngineersChanged();
}

void TelemetryController::setTelemetryReadings(const std::vector<SensorReading>& readings)
{
    m_telemetryReadings.clear();
    m_telemetryReadings.reserve(static_cast<int>(readings.size()));

    for(const SensorReading& reading : readings)
    {
        m_telemetryReadings.append(QVariantMap{
            {QStringLiteral("readingId"), reading.readingId},
            {QStringLiteral("runId"), reading.runId},
            {QStringLiteral("sensorId"), reading.sensorId},
            {QStringLiteral("timestamp"), reading.timestamp},
            {QStringLiteral("value"), reading.value},
        });
    }
    emit telemetryReadingsChanged();
}

void TelemetryController::setSensorStatistics(const QVariantMap& statistics)
{
    if(m_sensorStatistics == statistics)
    {
        return;
    }
    m_sensorStatistics = statistics;
    emit sensorStatisticsChanged();
}

void TelemetryController::setTrackPerformanceResults(const std::vector<TrackPerformanceRow>& rows)
{
    m_trackPerformanceResults.clear();
    m_trackPerformanceResults.reserve(static_cast<int>(rows.size()));

    for(const TrackPerformanceRow& row : rows)
    {
        m_trackPerformanceResults.append(QVariantMap{
            {QStringLiteral("runId"), row.runId},
            {QStringLiteral("lastName"), QString::fromStdString(row.lastName)},
            {QStringLiteral("trackName"), QString::fromStdString(row.trackName)},
            {QStringLiteral("lapTime"), row.lapTime},
            {QStringLiteral("wingAngleFront"), row.wingAngleFront},
        });
    }
    emit trackPerformanceResultsChanged();
}

void TelemetryController::setSensorWindowStats(const QVariantMap& stats)
{
    if(m_sensorWindowStats == stats)
    {
        return;
    }
    m_sensorWindowStats = stats;
    emit sensorWindowStatsChanged();
}
