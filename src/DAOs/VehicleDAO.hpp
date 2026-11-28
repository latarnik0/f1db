#pragma once
#include "Models/Models.hpp"
#include <sqlite3.h>
#include <string>
#include <vector>

class VehicleDAO
{
private:
    sqlite3* db;
    int countRunsForVehicle(int vehicleId);

public:
    VehicleDAO(sqlite3* db_connection);
    ~VehicleDAO();

    int addVehicle(const std::string& chassisCode);
    bool deleteVehicle(int vehicleId);
    std::vector<Vehicle> getAllVehicles();
    bool setRunSetup(int runId, double frontWingAngle, double rearWingAngle, double brakeBias, double suspensionStiffness);
    VehicleSetup getRunSetup(int runId);
    SetupComparison compareRunSetups(int runIdA, int runIdB);
    bool installPartOnVehicle(int vehicleId, int partId);
    bool removePartFromVehicle(int vehicleId, int partId);
    bool updateInstalledPartWear(int vehicleId, int partId, double wearPercent);
    std::vector<InstalledPart> getVehicleWithInstalledParts(int vehicleId);
};
