#include "InventoryDAO.hpp"
#include "Logger/Logger.hpp"
#include <string>

InventoryDAO::InventoryDAO(sqlite3* db_connection) : db(db_connection) {}
InventoryDAO::~InventoryDAO() {}

int InventoryDAO::addPart(const std::string& name, const std::string& category, int stockQuantity, double wearPercent)
{
    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: wear_percent must be 0..100");
        return -1;
    }

    if(stockQuantity < 0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: stock_quantity must be >= 0");
        return -1;
    }

    const char* sql = "INSERT INTO parts_inventory (name, category, stock_quantity, wear_percentage) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    int newId = -1;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, category.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 3, stockQuantity);
        sqlite3_bind_double(stmt, 4, wearPercent);
        if (sqlite3_step(stmt) == SQLITE_DONE)
        {
            newId = sqlite3_last_insert_rowid(db);
            Logger::getInstance().log(INFO, "INVENTORY: Entry added");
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

bool InventoryDAO::updatePart(int partId, const std::string& name, const std::string& category, int stockQuantity, double wearPercent)
{
    if(wearPercent < 0.0 || wearPercent > 100.0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: wear_percent must be 0..100");
        return false;
    }
    if(stockQuantity < 0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: stock_quantity must be >= 0");
        return false;
    }

    char* err = nullptr;
    if(sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "BEGIN failed");
        sqlite3_free(err);
        return false;
    }

    const char* partSql =
        "UPDATE parts_inventory SET name = ?, category = ?, stock_quantity = ?, wear_percentage = ? "
        "WHERE part_id = ?;";
    sqlite3_stmt* partStmt = nullptr;
    if(sqlite3_prepare_v2(db, partSql, -1, &partStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_text(partStmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(partStmt, 2, category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(partStmt, 3, stockQuantity);
    sqlite3_bind_double(partStmt, 4, wearPercent);
    sqlite3_bind_int(partStmt, 5, partId);
    if(sqlite3_step(partStmt) != SQLITE_DONE)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_finalize(partStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    if(sqlite3_changes(db) <= 0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: Part not found");
        sqlite3_finalize(partStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_finalize(partStmt);

    const char* installedSql = "UPDATE vehicle_parts SET wear_percentage = ? WHERE part_id = ?;";
    sqlite3_stmt* installedStmt = nullptr;
    if(sqlite3_prepare_v2(db, installedSql, -1, &installedStmt, nullptr) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_bind_double(installedStmt, 1, wearPercent);
    sqlite3_bind_int(installedStmt, 2, partId);
    if(sqlite3_step(installedStmt) != SQLITE_DONE)
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
        sqlite3_finalize(installedStmt);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }
    sqlite3_finalize(installedStmt);

    if(sqlite3_exec(db, "COMMIT;", nullptr, nullptr, &err) != SQLITE_OK)
    {
        Logger::getInstance().log(ERROR, err ? err : "COMMIT failed");
        sqlite3_free(err);
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return false;
    }

    Logger::getInstance().log(INFO, "INVENTORY: Part updated, installed wear synced by part_id");
    return true;
}

bool InventoryDAO::deletePart(const int& partId)
{
    sqlite3_stmt* countStmt = nullptr;
    int installCount = 0;
    bool countOk = false;
    if(sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM vehicle_parts WHERE part_id = ?;", -1, &countStmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(countStmt, 1, partId);
        if(sqlite3_step(countStmt) == SQLITE_ROW)
        {
            installCount = sqlite3_column_int(countStmt, 0);
            countOk = true;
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
    sqlite3_finalize(countStmt);

    if(!countOk)
    {
        return false;
    }

    if(installCount > 0)
    {
        Logger::getInstance().log(ERROR, "INVENTORY: Cannot delete part while installed on a vehicle");
        return false;
    }

    const char* sql = "DELETE FROM parts_inventory WHERE part_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, partId);
        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            if(sqlite3_changes(db) > 0)
            {
                result = true;
                Logger::getInstance().log(INFO, "INVENTORY: Entry deleted");
            }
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

Part InventoryDAO::getPartById(const int& partId)
{
    const char* sql = "SELECT part_id, name, category, stock_quantity, wear_percentage FROM parts_inventory WHERE part_id = ?;";
    sqlite3_stmt* stmt;
    Part p = {};

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, partId);
        if(sqlite3_step(stmt) == SQLITE_ROW)
        {
            p.id = sqlite3_column_int(stmt, 0);
            p.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            p.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            p.stockQuantity = sqlite3_column_int(stmt, 3);
            p.wearPercent = sqlite3_column_double(stmt, 4);
            sqlite3_finalize(stmt);
            Logger::getInstance().log(INFO, "INVENTORY: Entry retrieved");
            return p;
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return p;
}

std::vector<Part> InventoryDAO::getPartByPartName(const std::string& partName)
{
    const char* sql = "SELECT part_id, name, category, stock_quantity, wear_percentage FROM parts_inventory WHERE name = ?;";
    sqlite3_stmt* stmt;
    std::vector<Part> partsList = {};

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_text(stmt, 1, partName.c_str(), -1, SQLITE_TRANSIENT);
        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            Part p;
            p.id = sqlite3_column_int(stmt, 0);
            p.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            p.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            p.stockQuantity = sqlite3_column_int(stmt, 3);
            p.wearPercent = sqlite3_column_double(stmt, 4);
            partsList.push_back(p);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return partsList;
}

std::vector<Part> InventoryDAO::getPartByCategory(const std::string& category)
{
    const char* sql = "SELECT part_id, name, category, stock_quantity, wear_percentage FROM parts_inventory WHERE category = ?;";
    sqlite3_stmt* stmt;
    std::vector<Part> partsList = {};

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_text(stmt, 1, category.c_str(), -1, SQLITE_TRANSIENT);
        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            Part p;
            p.id = sqlite3_column_int(stmt, 0);
            p.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            p.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            p.stockQuantity = sqlite3_column_int(stmt, 3);
            p.wearPercent = sqlite3_column_double(stmt, 4);
            partsList.push_back(p);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return partsList;
}

std::vector<Part> InventoryDAO::getAllParts()
{
    const char* sql = "SELECT part_id, name, category, stock_quantity, wear_percentage FROM parts_inventory;";
    sqlite3_stmt* stmt;
    std::vector<Part> partsList;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            Part p;
            p.id = sqlite3_column_int(stmt, 0);
            p.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            p.category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            p.stockQuantity = sqlite3_column_int(stmt, 3);
            p.wearPercent = sqlite3_column_double(stmt, 4);
            partsList.push_back(p);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return partsList;
}

std::vector<CriticalWearPart> InventoryDAO::queryInstalledPartsWear(double minWear, const std::string& category)
{
    const char* sql =
        "SELECT pi.name, pi.wear_percentage, v.chassis_code "
        "FROM parts_inventory pi "
        "JOIN vehicle_parts vp ON pi.part_id = vp.part_id "
        "JOIN vehicles v ON vp.vehicle_id = v.vehicle_id "
        "WHERE pi.wear_percentage > ? AND pi.category = ? "
        "ORDER BY pi.wear_percentage DESC;";

    sqlite3_stmt* stmt;
    std::vector<CriticalWearPart> rows;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_double(stmt, 1, minWear);
        sqlite3_bind_text(stmt, 2, category.c_str(), -1, SQLITE_TRANSIENT);

        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            CriticalWearPart row;
            row.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            row.wearPercentage = sqlite3_column_double(stmt, 1);
            row.chassisCode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            rows.push_back(row);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return rows;
}
