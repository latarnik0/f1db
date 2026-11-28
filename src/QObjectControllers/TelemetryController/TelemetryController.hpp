#pragma once

#include "QueryHandler/QueryHandler.hpp"
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class TelemetryController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList sensors READ sensors NOTIFY sensorsChanged)
    Q_PROPERTY(QVariantList runs READ runs NOTIFY runsChanged)
    Q_PROPERTY(QVariantMap selectedRunDetails READ selectedRunDetails NOTIFY selectedRunDetailsChanged)
    Q_PROPERTY(QVariantList runEngineers READ runEngineers NOTIFY runEngineersChanged)
    Q_PROPERTY(QVariantList telemetryReadings READ telemetryReadings NOTIFY telemetryReadingsChanged)
    Q_PROPERTY(QVariantMap sensorStatistics READ sensorStatistics NOTIFY sensorStatisticsChanged)
    Q_PROPERTY(QVariantList trackPerformanceResults READ trackPerformanceResults NOTIFY trackPerformanceResultsChanged)
    Q_PROPERTY(QVariantMap sensorWindowStats READ sensorWindowStats NOTIFY sensorWindowStatsChanged)
    Q_PROPERTY(QString trackPerformanceStatus READ trackPerformanceStatus NOTIFY trackPerformanceStatusChanged)
    Q_PROPERTY(QString windowStatsStatus READ windowStatsStatus NOTIFY windowStatsStatusChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit TelemetryController(QueryHandler& queryHandler, QObject* parent = nullptr);

    QVariantList sensors() const;
    QVariantList runs() const;
    QVariantMap selectedRunDetails() const;
    QVariantList runEngineers() const;
    QVariantList telemetryReadings() const;
    QVariantMap sensorStatistics() const;
    QVariantList trackPerformanceResults() const;
    QVariantMap sensorWindowStats() const;
    QString trackPerformanceStatus() const;
    QString windowStatsStatus() const;
    QString statusMessage() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshRunsForSession(int sessionId);
    Q_INVOKABLE bool addSensor(const QString& name, const QString& unit);
    Q_INVOKABLE bool removeSensor(int sensorId);
    Q_INVOKABLE int startTelemetryRun(int sessionId, int vehicleId, int driverId);
    Q_INVOKABLE bool removeRun(int runId);
    Q_INVOKABLE bool setRunSectors(int runId, double sector1S, double sector2S, double sector3S, double lapTimeS);
    Q_INVOKABLE bool assignEngineerToRun(int runId, int engineerId);
    Q_INVOKABLE bool unassignEngineerFromRun(int runId, int engineerId);
    Q_INVOKABLE bool insertMockReadings(int runId);
    Q_INVOKABLE bool importReadingsFromCsv(int runId, const QString& filePath);
    Q_INVOKABLE bool exportRunToCsv(int runId, const QString& filePath);
    Q_INVOKABLE void loadRunDetails(int runId);
    Q_INVOKABLE void loadEngineersForRun(int runId);
    Q_INVOKABLE void loadRunTelemetry(int runId, int sensorId);
    Q_INVOKABLE QVariantList fetchRunTelemetry(int runId, int sensorId);
    Q_INVOKABLE void loadSensorStatistics(int runId, int sensorId);
    Q_INVOKABLE void queryTrackPerformance(const QString& trackName, double maxLapTime);
    Q_INVOKABLE void getSensorWindowStats(int runId, const QString& sensorName, double t0, double t1);

signals:
    void sensorsChanged();
    void runsChanged();
    void selectedRunDetailsChanged();
    void runEngineersChanged();
    void telemetryReadingsChanged();
    void sensorStatisticsChanged();
    void trackPerformanceResultsChanged();
    void sensorWindowStatsChanged();
    void trackPerformanceStatusChanged();
    void windowStatsStatusChanged();
    void statusMessageChanged();

private:
    void setStatusMessage(const QString& message);
    void setTrackPerformanceStatus(const QString& message);
    void setWindowStatsStatus(const QString& message);
    void setSensors(const std::vector<Sensor>& sensors);
    void setRuns(const std::vector<TelemetryRun>& runs);
    void setSelectedRunDetails(const QVariantMap& details);
    void setRunEngineers(const std::vector<Engineer>& engineers);
    void setTelemetryReadings(const std::vector<SensorReading>& readings);
    void setSensorStatistics(const QVariantMap& statistics);
    void setTrackPerformanceResults(const std::vector<TrackPerformanceRow>& rows);
    void setSensorWindowStats(const QVariantMap& stats);

    QueryHandler& m_queryHandler;
    QVariantList m_sensors;
    QVariantList m_runs;
    QVariantList m_runEngineers;
    QVariantList m_telemetryReadings;
    QVariantList m_trackPerformanceResults;
    QVariantMap m_selectedRunDetails;
    QVariantMap m_sensorStatistics;
    QVariantMap m_sensorWindowStats;
    QString m_trackPerformanceStatus;
    QString m_windowStatsStatus;
    QString m_statusMessage;
};
