#include "Models/Models.hpp"
#include "Logger/Logger.hpp"
#include "DAOs/VehicleDAO.hpp"

VehicleDAO::VehicleDAO(sqlite3* db_connection) : db(db_connection) {}
VehicleDAO::~VehicleDAO() {}

int VehicleDAO::countRunsForVehicle(int vehicleId)
{
    const char* sql = "SELECT COUNT(*) FROM telemetry_runs WHERE vehicle_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    int count = 0;
    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, vehicleId);
        if(sqlite3_step(stmt) == SQLITE_ROW)
        {
            count = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return count;
}

int VehicleDAO::addVehicle(const std::string& chassisCode)
{
    const char* sql = "INSERT INTO vehicles (chassis_code) VALUES (?);";
    sqlite3_stmt* stmt = nullptr;
    int newId = -1;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_text(stmt, 1, chassisCode.c_str(), -1, SQLITE_TRANSIENT);

        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            newId = static_cast<int>(sqlite3_last_insert_rowid(db));
            Logger::getInstance().log(INFO, "VEHICLE: Vehicle added");
        }
        else
        {
            Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return newId;
}

bool VehicleDAO::deleteVehicle(int vehicleId)
{
    const int runCount = countRunsForVehicle(vehicleId);
    if(runCount > 0)
    {
        Logger::getInstance().log(ERROR, "VEHICLE: Cannot delete vehicle with existing runs — delete runs first");
        return false;
    }

    const char* sql = "DELETE FROM vehicles WHERE vehicle_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        return false;
    }

    sqlite3_bind_int(stmt, 1, vehicleId);
    if(sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) > 0)
    {
        result = true;
        Logger::getInstance().log(INFO, "VEHICLE: Vehicle deleted");
    }
    else if(sqlite3_errcode(db) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return result;
}

std::vector<Vehicle> VehicleDAO::getAllVehicles()
{
    const char* sql = "SELECT vehicle_id, chassis_code FROM vehicles;";
    sqlite3_stmt* stmt = nullptr;
    std::vector<Vehicle> vehiclesList;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            Vehicle v;
            v.id = sqlite3_column_int(stmt, 0);
            v.chassisCode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            vehiclesList.push_back(v);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return vehiclesList;
}

bool VehicleDAO::setRunSetup(int runId, double frontWingAngle, double rearWingAngle, double brakeBias, double suspensionStiffness)
{
    const char* sql =
        "INSERT INTO vehicle_setups (run_id, wing_angle_front, wing_angle_rear, brake_bias, suspension_stiffness) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON CONFLICT(run_id) DO UPDATE SET "
        "wing_angle_front = excluded.wing_angle_front, "
        "wing_angle_rear = excluded.wing_angle_rear, "
        "brake_bias = excluded.brake_bias, "
        "suspension_stiffness = excluded.suspension_stiffness;";
    sqlite3_stmt* stmt = nullptr;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, runId);
        sqlite3_bind_double(stmt, 2, frontWingAngle);
        sqlite3_bind_double(stmt, 3, rearWingAngle);
        sqlite3_bind_double(stmt, 4, brakeBias);
        sqlite3_bind_double(stmt, 5, suspensionStiffness);

        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            result = true;
            Logger::getInstance().log(INFO, "VEHICLE: Setup saved");
        }
        else
        {
            Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return result;
}

VehicleSetup VehicleDAO::getRunSetup(int runId)
{
    const char* sql = "SELECT setup_id, run_id, wing_angle_front, wing_angle_rear, brake_bias, suspension_stiffness FROM vehicle_setups WHERE run_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    VehicleSetup vs = {};

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, runId);

        if(sqlite3_step(stmt) == SQLITE_ROW)
        {
            vs.id = sqlite3_column_int(stmt, 0);
            vs.runId = sqlite3_column_int(stmt, 1);
            vs.frontWingAngle = sqlite3_column_double(stmt, 2);
            vs.rearWingAngle = sqlite3_column_double(stmt, 3);
            vs.brakeBias = sqlite3_column_double(stmt, 4);
            vs.suspensionStiffness = sqlite3_column_double(stmt, 5);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return vs;
}

SetupComparison VehicleDAO::compareRunSetups(int runIdA, int runIdB)
{
    SetupComparison comparison = {};
    comparison.runIdA = runIdA;
    comparison.runIdB = runIdB;

    const VehicleSetup setupA = getRunSetup(runIdA);
    const VehicleSetup setupB = getRunSetup(runIdB);

    comparison.validA = setupA.id > 0 && setupA.runId > 0;
    comparison.validB = setupB.id > 0 && setupB.runId > 0;

    if(!comparison.validA || !comparison.validB)
    {
        return comparison;
    }

    comparison.frontWingAngle.valueA = setupA.frontWingAngle;
    comparison.frontWingAngle.valueB = setupB.frontWingAngle;
    comparison.frontWingAngle.delta = setupB.frontWingAngle - setupA.frontWingAngle;

    comparison.rearWingAngle.valueA = setupA.rearWingAngle;
    comparison.rearWingAngle.valueB = setupB.rearWingAngle;
    comparison.rearWingAngle.delta = setupB.rearWingAngle - setupA.rearWingAngle;

    comparison.brakeBias.valueA = setupA.brakeBias;
    comparison.brakeBias.valueB = setupB.brakeBias;
    comparison.brakeBias.delta = setupB.brakeBias - setupA.brakeBias;

    comparison.suspensionStiffness.valueA = setupA.suspensionStiffness;
    comparison.suspensionStiffness.valueB = setupB.suspensionStiffness;
    comparison.suspensionStiffness.delta = setupB.suspensionStiffness - setupA.suspensionStiffness;

    return comparison;
}

bool VehicleDAO::installPartOnVehicle(int vehicleId, int partId)
{
    char* err = nullptr;
    if(sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "BEGIN failed");
        sqlite3_free(err);
        return false;
    }

    sqlite3_stmt* stockStmt = nullptr;
    int stock = 0;
    double wear = 0.0;
    if(sqlite3_prepare_v2(db, "SELECT stock_quantity, wear_percentage FROM parts_inventory WHERE part_id = ?;", -1, &stockStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_int(stockStmt, 1, partId);
    if(sqlite3_step(stockStmt) != SQLITE_ROW)
    {
        sqlite3_finalize(stockStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        Logger::getInstance().log(ERROR, "VEHICLE: Part not found");
        return false;
    }
    stock = sqlite3_column_int(stockStmt, 0);
    wear = sqlite3_column_double(stockStmt, 1);
    sqlite3_finalize(stockStmt);

    if(stock <= 0)
    {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        Logger::getInstance().log(ERROR, "VEHICLE: No stock available");
        return false;
    }

    sqlite3_stmt* insertStmt = nullptr;
    if(sqlite3_prepare_v2(db,
            "INSERT INTO vehicle_parts (vehicle_id, part_id, wear_percentage, serial) VALUES (?, ?, ?, '');",
            -1, &insertStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_int(insertStmt, 1, vehicleId);
    sqlite3_bind_int(insertStmt, 2, partId);
    sqlite3_bind_double(insertStmt, 3, wear);
    if(sqlite3_step(insertStmt) != SQLITE_DONE)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_finalize(insertStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_finalize(insertStmt);

    sqlite3_stmt* updateStmt = nullptr;
    if(sqlite3_prepare_v2(db, "UPDATE parts_inventory SET stock_quantity = stock_quantity - 1 WHERE part_id = ?;", -1, &updateStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_int(updateStmt, 1, partId);
    if(sqlite3_step(updateStmt) != SQLITE_DONE)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_finalize(updateStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_finalize(updateStmt);

    if(sqlite3_exec(db, "COMMIT;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "COMMIT failed");
        sqlite3_free(err);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }

    Logger::getInstance().log(INFO, "VEHICLE: Part installed (stock decremented)");
    return true;
}

bool VehicleDAO::removePartFromVehicle(int vehicleId, int partId)
{
    char* err = nullptr;
    if(sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "BEGIN failed");
        sqlite3_free(err);
        return false;
    }

    sqlite3_stmt* delStmt = nullptr;
    if(sqlite3_prepare_v2(db, "DELETE FROM vehicle_parts WHERE vehicle_id = ? AND part_id = ?;", -1, &delStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_int(delStmt, 1, vehicleId);
    sqlite3_bind_int(delStmt, 2, partId);
    if(sqlite3_step(delStmt) != SQLITE_DONE || sqlite3_changes(db) <= 0)
    {
        sqlite3_finalize(delStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        Logger::getInstance().log(ERROR, "VEHICLE: Part not installed on vehicle");
        return false;
    }
    sqlite3_finalize(delStmt);

    sqlite3_stmt* updateStmt = nullptr;
    if(sqlite3_prepare_v2(db, "UPDATE parts_inventory SET stock_quantity = stock_quantity + 1 WHERE part_id = ?;", -1, &updateStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_int(updateStmt, 1, partId);
    if(sqlite3_step(updateStmt) != SQLITE_DONE)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_finalize(updateStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_finalize(updateStmt);

    if(sqlite3_exec(db, "COMMIT;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "COMMIT failed");
        sqlite3_free(err);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }

    Logger::getInstance().log(INFO, "VEHICLE: Part removed (stock restored)");
    return true;
}

bool VehicleDAO::updateInstalledPartWear(int vehicleId, int partId, double wearPercent)
{
    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        Logger::getInstance().log(ERROR, "VEHICLE: wear must be 0..100");
        return false;
    }

    const char* sql = "UPDATE vehicle_parts SET wear_percentage = ? WHERE vehicle_id = ? AND part_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_double(stmt, 1, wearPercent);
        sqlite3_bind_int(stmt, 2, vehicleId);
        sqlite3_bind_int(stmt, 3, partId);
        if(sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) > 0)
        {
            result = true;
            Logger::getInstance().log(INFO, "VEHICLE: Installed part wear updated");
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return result;
}

std::vector<InstalledPart> VehicleDAO::getVehicleWithInstalledParts(int vehicleId)
{
    const char* sql =
        "SELECT p.part_id, p.name, p.category, vp.installation_date, vp.wear_percentage, vp.serial "
        "FROM vehicle_parts vp "
        "JOIN parts_inventory p ON vp.part_id = p.part_id "
        "WHERE vp.vehicle_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    std::vector<InstalledPart> installedPartsList;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, vehicleId);

        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            InstalledPart ip;
            ip.partId = sqlite3_column_int(stmt, 0);
            ip.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            ip.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            const char* installedAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            ip.installedAt = installedAt != nullptr ? installedAt : "";
            ip.wearPercent = sqlite3_column_double(stmt, 4);
            const char* serial = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            ip.serial = serial != nullptr ? serial : "";
            installedPartsList.push_back(ip);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return installedPartsList;
}
