#include "DatabaseManager/DatabaseManager.hpp"
#include <sqlite3.h>
#include <string>

DatabaseManager::DatabaseManager(const char* db_path) : db(nullptr)
{
    reopen(db_path);
}

DatabaseManager::~DatabaseManager()
{
    if(db)
    {
        sqlite3_close(db);
        Logger::getInstance().log(INFO, "DBMAN: Closed connection with database.\n");
        db = nullptr;
    }
}

bool DatabaseManager::reopen(const char* db_path)
{
    if(db)
    {
        sqlite3_close(db);
        db = nullptr;
    }

    if(sqlite3_open(db_path, &db) != SQLITE_OK)
    {
        Logger::getInstance().log(CRITICAL, "DBMAN: Cannot open/create database!\n");
        if(db)
        {
            sqlite3_close(db);
        }
        db = nullptr;
        return false;
    }

    Logger::getInstance().log(INFO, "DBMAN: Connected with database.\n");
    if(!execSql("PRAGMA foreign_keys = ON;"))
    {
        Logger::getInstance().log(ERROR, "DBMAN: Failed to enable foreign_keys");
    }
    ensureSchema();
    migrateToCurrent();
    ensureIndexes();
    return true;
}

sqlite3* DatabaseManager::getConnection()
{
    return db;
}

bool DatabaseManager::isConnected() const
{
    return db != nullptr;
}

bool DatabaseManager::execSql(const std::string& sql)
{
    if(!db)
    {
        return false;
    }

    char* errMsg = nullptr;
    if(sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK)
    {
        std::string message = "DBMAN: SQL failed";
        if(errMsg != nullptr)
        {
            message += ": ";
            message += errMsg;
            sqlite3_free(errMsg);
        }
        Logger::getInstance().log(ERROR, message);
        return false;
    }
    return true;
}

bool DatabaseManager::tableHasColumn(const std::string& table, const std::string& column)
{
    const std::string sql = "PRAGMA table_info(" + table + ");";
    sqlite3_stmt* stmt = nullptr;
    bool found = false;

    if(sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    while(sqlite3_step(stmt) == SQLITE_ROW)
    {
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        if(name && column == reinterpret_cast<const char*>(name))
        {
            found = true;
            break;
        }
    }
    sqlite3_finalize(stmt);
    return found;
}

int DatabaseManager::currentSchemaVersion()
{
    sqlite3_stmt* stmt = nullptr;
    int version = 0;
    if(sqlite3_prepare_v2(db, "SELECT version FROM schema_version LIMIT 1;", -1, &stmt, nullptr) == SQLITE_OK)
    {
        if(sqlite3_step(stmt) == SQLITE_ROW)
        {
            version = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return version;
}

void DatabaseManager::setSchemaVersion(int version)
{
    execSql("DELETE FROM schema_version;");
    execSql("INSERT INTO schema_version(version) VALUES(" + std::to_string(version) + ");");
}

void DatabaseManager::ensureSchema()
{
    execSql(
        "CREATE TABLE IF NOT EXISTS schema_version ("
        "version INTEGER NOT NULL"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS drivers ("
        "driver_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "first_name TEXT NOT NULL,"
        "last_name TEXT NOT NULL,"
        "experience_lvl INTEGER NOT NULL DEFAULT 1 CHECK(experience_lvl >= 1 AND experience_lvl <= 5)"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS engineers ("
        "engineer_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "first_name TEXT NOT NULL,"
        "last_name TEXT NOT NULL,"
        "division TEXT NOT NULL"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS tracks ("
        "track_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "location TEXT NOT NULL"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS sensors ("
        "sensor_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL UNIQUE,"
        "unit TEXT NOT NULL"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS vehicles ("
        "vehicle_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "chassis_code TEXT NOT NULL UNIQUE"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS parts_inventory ("
        "part_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "stock_quantity INTEGER NOT NULL DEFAULT 0,"
        "wear_percentage REAL NOT NULL DEFAULT 0"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS vehicle_parts ("
        "vehicle_id INTEGER NOT NULL REFERENCES vehicles(vehicle_id) ON DELETE CASCADE,"
        "part_id INTEGER NOT NULL REFERENCES parts_inventory(part_id) ON DELETE CASCADE,"
        "installation_date DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "wear_percentage REAL NOT NULL DEFAULT 0,"
        "serial TEXT NOT NULL DEFAULT '',"
        "PRIMARY KEY(vehicle_id, part_id)"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS race_sessions ("
        "session_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "track_id INTEGER NOT NULL REFERENCES tracks(track_id),"
        "session_type TEXT NOT NULL DEFAULT '',"
        "session_date DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "weather TEXT NOT NULL DEFAULT ''"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS telemetry_runs ("
        "run_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "session_id INTEGER NOT NULL REFERENCES race_sessions(session_id) ON DELETE CASCADE,"
        "vehicle_id INTEGER NOT NULL REFERENCES vehicles(vehicle_id),"
        "driver_id INTEGER NOT NULL REFERENCES drivers(driver_id),"
        "lap_time REAL NOT NULL DEFAULT 0,"
        "sector_1 REAL NOT NULL DEFAULT 0,"
        "sector_2 REAL NOT NULL DEFAULT 0,"
        "sector_3 REAL NOT NULL DEFAULT 0"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS vehicle_setups ("
        "setup_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "run_id INTEGER NOT NULL UNIQUE REFERENCES telemetry_runs(run_id) ON DELETE CASCADE,"
        "wing_angle_front REAL NOT NULL DEFAULT 0,"
        "wing_angle_rear REAL NOT NULL DEFAULT 0,"
        "brake_bias REAL NOT NULL DEFAULT 50,"
        "suspension_stiffness REAL NOT NULL DEFAULT 0"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS run_engineers ("
        "run_id INTEGER NOT NULL REFERENCES telemetry_runs(run_id) ON DELETE CASCADE,"
        "engineer_id INTEGER NOT NULL REFERENCES engineers(engineer_id) ON DELETE CASCADE,"
        "PRIMARY KEY(run_id, engineer_id)"
        ");"
    );

    execSql(
        "CREATE TABLE IF NOT EXISTS sensor_readings ("
        "reading_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "run_id INTEGER NOT NULL REFERENCES telemetry_runs(run_id) ON DELETE CASCADE,"
        "sensor_id INTEGER NOT NULL REFERENCES sensors(sensor_id),"
        "timestamp REAL NOT NULL,"
        "value REAL NOT NULL"
        ");"
    );
}

void DatabaseManager::migrateToCurrent()
{
    int version = currentSchemaVersion();
    if(version <= 0)
    {
        // Existing DBs created before schema_version: treat as v1 then upgrade.
        version = 1;
        setSchemaVersion(1);
        Logger::getInstance().log(INFO, "DBMAN: Initialized schema_version=1");
    }

    if(version < 2)
    {
        Logger::getInstance().log(INFO, "DBMAN: Migrating schema to v2");

        if(!tableHasColumn("vehicle_parts", "wear_percentage"))
        {
            execSql("ALTER TABLE vehicle_parts ADD COLUMN wear_percentage REAL NOT NULL DEFAULT 0;");
        }
        if(!tableHasColumn("vehicle_parts", "serial"))
        {
            execSql("ALTER TABLE vehicle_parts ADD COLUMN serial TEXT NOT NULL DEFAULT '';");
        }

        execSql(
            "UPDATE vehicle_parts "
            "SET wear_percentage = ("
            "  SELECT pi.wear_percentage FROM parts_inventory pi WHERE pi.part_id = vehicle_parts.part_id"
            ") "
            "WHERE wear_percentage = 0;"
        );

        execSql("CREATE UNIQUE INDEX IF NOT EXISTS idx_sensors_name ON sensors(name);");
        setSchemaVersion(2);
        Logger::getInstance().log(INFO, "DBMAN: Schema migrated to v2");
    }
}

void DatabaseManager::ensureIndexes()
{
    execSql("CREATE INDEX IF NOT EXISTS idx_sensor_readings_run_sensor_ts ON sensor_readings(run_id, sensor_id, timestamp);");
    execSql("CREATE INDEX IF NOT EXISTS idx_telemetry_runs_session ON telemetry_runs(session_id);");
    execSql("CREATE INDEX IF NOT EXISTS idx_race_sessions_track ON race_sessions(track_id);");
    execSql("CREATE UNIQUE INDEX IF NOT EXISTS idx_sensors_name ON sensors(name);");
}
