#pragma once
#include "Logger/Logger.hpp"
#include <sqlite3.h>
#include <string>

class DatabaseManager
{
private:
    sqlite3* db;

    void ensureSchema();
    void ensureIndexes();
    bool execSql(const std::string& sql);

public:
    DatabaseManager(const char* db_path);
    ~DatabaseManager();
    sqlite3* getConnection();
    bool isConnected() const;
    bool reopen(const char* db_path);
};
