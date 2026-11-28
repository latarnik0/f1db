#include "QueryHandler/QueryHandler.hpp"
#include "Mocks/MockReadings.hpp"

QueryHandler::QueryHandler(sqlite3* db_connection) :
    inventory(db_connection),
    personnel(db_connection),
    session(db_connection),
    telemetry(db_connection),
    vehicle(db_connection) {}

QueryHandler::~QueryHandler() {}

int QueryHandler::addPart(const std::string& name, const std::string& category, int stockQuantity, double wearPercent)
{
    return inventory.addPart(name, category, stockQuantity, wearPercent);
}

bool QueryHandler::updatePartWear(int partId, double wearPercent)
{
    return inventory.updatePartWear(partId, wearPercent);
}

bool QueryHandler::updatePart(int partId, const std::string& name, const std::string& category, int stockQuantity, double wearPercent)
{
    return inventory.updatePart(partId, name, category, stockQuantity, wearPercent);
}

bool QueryHandler::deletePart(const int& partId)
{
    return inventory.deletePart(partId);
}

Part QueryHandler::getPartById(const int& partId)
{
    return inventory.getPartById(partId);
}

std::vector<Part> QueryHandler::getPartByPartName(const std::string& partName)
{
    return inventory.getPartByPartName(partName);
}

std::vector<Part> QueryHandler::getPartByCategory(const std::string& category)
{
    return inventory.getPartByCategory(category);
}

std::vector<Part> QueryHandler::getAllParts()
{
    return inventory.getAllParts();
}

std::vector<CriticalWearPart> QueryHandler::queryInstalledPartsWear(double minWear, const std::string& category)
{
    return inventory.queryInstalledPartsWear(minWear, category);
}

int QueryHandler::addDriver(const std::string& firstName, const std::string& lastName, const int& experienceLvl)
{
    return personnel.addDriver(firstName, lastName, experienceLvl);
}

bool QueryHandler::deleteDriver(const int& driverId)
{
    return personnel.deleteDriver(driverId);
}

bool QueryHandler::updateDriverExperience(const int& driverId, const int& newLvl)
{
    return personnel.updateDriverExperience(driverId, newLvl);
}

Driver QueryHandler::getDriverById(const int& driverId)
{
    return personnel.getDriverById(driverId);
}

std::vector<Driver> QueryHandler::getAllDrivers()
{
    return personnel.getAllDrivers();
}

std::vector<Driver> QueryHandler::getDriverByLastName(const std::string& lastName)
{
    return personnel.getDriverByLastName(lastName);
}

std::vector<Driver> QueryHandler::getDriverByExpLvl(const int& experienceLvl)
{
    return personnel.getDriverByExpLvl(experienceLvl);
}

int QueryHandler::addEngineer(const std::string& firstName, const std::string& lastName, const std::string& division)
{
    return personnel.addEngineer(firstName, lastName, division);
}

bool QueryHandler::deleteEngineer(const int& engineerId)
{
    return personnel.deleteEngineer(engineerId);
}

Engineer QueryHandler::getEngineerById(const int& engineerId)
{
    return personnel.getEngineerById(engineerId);
}

std::vector<Engineer> QueryHandler::getAllEngineers()
{
    return personnel.getAllEngineers();
}

std::vector<Engineer> QueryHandler::getEngineerByLastName(const std::string& lastName)
{
    return personnel.getEngineerByLastName(lastName);
}

std::vector<Engineer> QueryHandler::getEngineerByDivision(const std::string& division)
{
    return personnel.getEngineerByDivision(division);
}

int QueryHandler::addSensor(const std::string& name, const std::string& unit)
{
    return telemetry.addSensor(name, unit);
}

bool QueryHandler::deleteSensor(int sensorId)
{
    return telemetry.deleteSensor(sensorId);
}

std::vector<Sensor> QueryHandler::getAllSensors()
{
    return telemetry.getAllSensors();
}

int QueryHandler::findSensorIdByName(const std::string& name)
{
    return telemetry.findSensorIdByName(name);
}

std::vector<TelemetryRun> QueryHandler::getAllRuns()
{
    return telemetry.getAllRuns();
}

std::vector<TelemetryRun> QueryHandler::getRunsBySession(int sessionId)
{
    return telemetry.getRunsBySession(sessionId);
}

bool QueryHandler::deleteRun(int runId)
{
    return telemetry.deleteRun(runId);
}

int QueryHandler::startTelemetryRun(int sessionId, int vehicleId, int driverId)
{
    return telemetry.startTelemetryRun(sessionId, vehicleId, driverId);
}

bool QueryHandler::setRunSectors(int runId, double sector1S, double sector2S, double sector3S, double lapTimeS)
{
    return telemetry.setRunSectors(runId, sector1S, sector2S, sector3S, lapTimeS);
}

bool QueryHandler::assignEngineerToRun(int runId, int engineerId)
{
    return telemetry.assignEngineerToRun(runId, engineerId);
}

bool QueryHandler::unassignEngineerFromRun(int runId, int engineerId)
{
    return telemetry.unassignEngineerFromRun(runId, engineerId);
}

void QueryHandler::clearReadingsForRun(int runId)
{
    telemetry.clearReadingsForRun(runId);
}

bool QueryHandler::insertMockReadings(std::vector<std::vector<MockSensorReading>>& sensorData)
{
    return telemetry.insertBatch(sensorData);
}

bool QueryHandler::insertReadings(const std::vector<SensorReading>& readings)
{
    return telemetry.insertReadings(readings);
}

RunDetails QueryHandler::getRunDetails(int runId)
{
    return telemetry.getRunDetails(runId);
}

std::vector<Engineer> QueryHandler::getEngineersForRun(int runId)
{
    return telemetry.getEngineersForRun(runId);
}

std::vector<SensorReading> QueryHandler::getRunTelemetry(int runId, int sensorId)
{
    return telemetry.getRunTelemetry(runId, sensorId);
}

SensorStatistics QueryHandler::getSensorStatistics(int runId, int sensorId)
{
    return telemetry.getSensorStatistics(runId, sensorId);
}

std::vector<TrackPerformanceRow> QueryHandler::queryTrackPerformance(const std::string& trackName, double maxLapTime)
{
    return telemetry.queryTrackPerformance(trackName, maxLapTime);
}

SensorWindowStatistics QueryHandler::getSensorWindowStats(int runId, const std::string& sensorName, double t0, double t1)
{
    return telemetry.getSensorWindowStats(runId, sensorName, t0, t1);
}

int QueryHandler::addTrack(const std::string& name, const std::string& location)
{
    return session.addTrack(name, location);
}

bool QueryHandler::deleteTrack(int trackId)
{
    return session.deleteTrack(trackId);
}

std::vector<Track> QueryHandler::getAllTracks()
{
    return session.getAllTracks();
}

int QueryHandler::startSession(int trackId, const std::string& sessionType, const std::string& weather)
{
    return session.startSession(trackId, sessionType, weather);
}

bool QueryHandler::deleteSession(int sessionId)
{
    return session.deleteSession(sessionId);
}

std::vector<RaceSession> QueryHandler::getAllSessions()
{
    return session.getAllSessions();
}

SessionDetails QueryHandler::getSessionDetails(int sessionId)
{
    return session.getSessionDetails(sessionId);
}

int QueryHandler::addVehicle(const std::string& chassisCode)
{
    return vehicle.addVehicle(chassisCode);
}

bool QueryHandler::deleteVehicle(int vehicleId)
{
    return vehicle.deleteVehicle(vehicleId);
}

std::vector<Vehicle> QueryHandler::getAllVehicles()
{
    return vehicle.getAllVehicles();
}

bool QueryHandler::setRunSetup(int runId, double frontWingAngle, double rearWingAngle, double brakeBias, double suspensionStiffness)
{
    return vehicle.setRunSetup(runId, frontWingAngle, rearWingAngle, brakeBias, suspensionStiffness);
}

VehicleSetup QueryHandler::getRunSetup(int runId)
{
    return vehicle.getRunSetup(runId);
}

SetupComparison QueryHandler::compareRunSetups(int runIdA, int runIdB)
{
    return vehicle.compareRunSetups(runIdA, runIdB);
}

bool QueryHandler::installPartOnVehicle(int vehicleId, int partId)
{
    return vehicle.installPartOnVehicle(vehicleId, partId);
}

bool QueryHandler::removePartFromVehicle(int vehicleId, int partId)
{
    return vehicle.removePartFromVehicle(vehicleId, partId);
}

bool QueryHandler::updateInstalledPartWear(int vehicleId, int partId, double wearPercent)
{
    return vehicle.updateInstalledPartWear(vehicleId, partId, wearPercent);
}

std::vector<InstalledPart> QueryHandler::getVehicleWithInstalledParts(int vehicleId)
{
    return vehicle.getVehicleWithInstalledParts(vehicleId);
}
