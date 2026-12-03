#pragma once
#include "Logger/Logger.hpp"
#include <sqlite3.h>
#include <string>

class DatabaseManager
{
private:
    sqlite3* db;
    static constexpr int kSchemaVersion = 2;

    void ensureSchema();
    void ensureIndexes();
    void migrateToCurrent();
    int currentSchemaVersion();
    void setSchemaVersion(int version);
    bool execSql(const std::string& sql);
    bool tableHasColumn(const std::string& table, const std::string& column);

public:
    DatabaseManager(const char* db_path);
    ~DatabaseManager();
    sqlite3* getConnection();
    bool isConnected() const;
    bool reopen(const char* db_path);
};
