#pragma once
#include <sqlite3.h>
#include <string>
#include <vector>
#include "Mocks/MockReadings.hpp"
#include "Models/Models.hpp"

class TelemetryDAO
{
private:
    sqlite3* db;

public:
    TelemetryDAO(sqlite3* db_connection);
    ~TelemetryDAO();

    int addSensor(const std::string& name, const std::string& unit);
    bool deleteSensor(int sensorId);
    std::vector<Sensor> getAllSensors();
    int findSensorIdByName(const std::string& name);
    std::vector<TelemetryRun> getAllRuns();
    std::vector<TelemetryRun> getRunsBySession(int sessionId);
    int startTelemetryRun(int sessionId, int vehicleId, int driverId);
    bool deleteRun(int runId);
    bool setRunSectors(int runId, double sector1S, double sector2S, double sector3S, double lapTimeS);
    bool assignEngineerToRun(int runId, int engineerId);
    bool unassignEngineerFromRun(int runId, int engineerId);
    void clearReadingsForRun(int runId);
    bool insertBatch(const std::vector<std::vector<MockSensorReading>>& sensorData);
    bool insertReadings(const std::vector<SensorReading>& readings);
    RunDetails getRunDetails(int runId);
    std::vector<Engineer> getEngineersForRun(int runId);
    std::vector<SensorReading> getRunTelemetry(int runId, int sensorId);
    SensorStatistics getSensorStatistics(int runId, int sensorId);
    std::vector<TrackPerformanceRow> queryTrackPerformance(const std::string& trackName, double maxLapTime);
    SensorWindowStatistics getSensorWindowStats(int runId, const std::string& sensorName, double t0, double t1);
    int countReadingsForSensor(int sensorId);
};
