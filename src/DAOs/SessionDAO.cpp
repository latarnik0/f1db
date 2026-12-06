#include "Logger/Logger.hpp"
#include "DAOs/SessionDAO.hpp"

SessionDAO::SessionDAO(sqlite3* db_connection) : db(db_connection) {}
SessionDAO::~SessionDAO() {}

int SessionDAO::addTrack(const std::string& name, const std::string& location)
{
    const char* sql = "INSERT INTO tracks (name, location) VALUES (?, ?);";
    sqlite3_stmt* stmt;
    int newId = -1;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) 
    {
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, location.c_str(), -1, SQLITE_TRANSIENT);

        if(sqlite3_step(stmt) == SQLITE_DONE) 
        {
            newId = sqlite3_last_insert_rowid(db);
            Logger::getInstance().log(INFO, "SESSION: Track added");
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

std::vector<Track> SessionDAO::getAllTracks()
{
    const char* sql = "SELECT track_id, name, location FROM tracks;";
    sqlite3_stmt* stmt;
    std::vector<Track> tracksList;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) 
    {
        while(sqlite3_step(stmt) == SQLITE_ROW) 
        {
            Track t;
            t.id = sqlite3_column_int(stmt, 0);
            t.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            const char* location = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            t.location = location != nullptr ? location : "";
            tracksList.push_back(t);
        }
    }
    else
    { 
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db)); 
    }
    sqlite3_finalize(stmt);
    return tracksList;
}

bool SessionDAO::deleteTrack(int trackId)
{
    sqlite3_stmt* countStmt = nullptr;
    int sessionCount = 0;
    bool countOk = false;
    if(sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM race_sessions WHERE track_id = ?;", -1, &countStmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(countStmt, 1, trackId);
        if(sqlite3_step(countStmt) == SQLITE_ROW)
        {
            sessionCount = sqlite3_column_int(countStmt, 0);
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

    if(sessionCount > 0)
    {
        Logger::getInstance().log(ERROR, "SESSION: Cannot delete track with existing sessions — delete sessions first");
        return false;
    }

    const char* sql = "DELETE FROM tracks WHERE track_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, trackId);

        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            if(sqlite3_changes(db) > 0)
            {
                result = true;
                Logger::getInstance().log(INFO, "SESSION: Track deleted");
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

int SessionDAO::startSession(int trackId, const std::string& sessionType, const std::string& weather)
{
    const char* sql = "INSERT INTO race_sessions (track_id, session_type, weather) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt;
    int newId = -1;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, trackId);
        sqlite3_bind_text(stmt, 2, sessionType.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, weather.c_str(), -1, SQLITE_TRANSIENT);

        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            newId = sqlite3_last_insert_rowid(db);
            Logger::getInstance().log(INFO, "SESSION: New session added");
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

bool SessionDAO::deleteSession(int sessionId)
{
    const char* sql = "DELETE FROM race_sessions WHERE session_id = ?;";
    sqlite3_stmt* stmt;
    bool result = false;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, sessionId);

        if(sqlite3_step(stmt) == SQLITE_DONE)
        {
            if(sqlite3_changes(db) > 0)
            {
                result = true;
                Logger::getInstance().log(INFO, "SESSION: Session deleted");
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

std::vector<RaceSession> SessionDAO::getAllSessions()
{
    const char* sql = "SELECT session_id, track_id, session_type, session_date, weather FROM race_sessions;";
    sqlite3_stmt* stmt;
    std::vector<RaceSession> sessionsList;

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            RaceSession rs;
            rs.id = sqlite3_column_int(stmt, 0);
            rs.trackId = sqlite3_column_int(stmt, 1);
            const char* sessionType = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            rs.sessionType = sessionType != nullptr ? sessionType : "";
            const char* sessionDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            rs.sessionDate = sessionDate != nullptr ? sessionDate : "";
            const char* weather = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            rs.weather = weather != nullptr ? weather : "";
            sessionsList.push_back(rs);
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return sessionsList;
}

SessionDetails SessionDAO::getSessionDetails(int sessionId)
{
    const char* sql = "SELECT rs.session_id, rs.session_date, t.track_id, t.name, t.location, "
                      "rs.session_type, rs.weather "
                      "FROM race_sessions rs "
                      "JOIN tracks t ON rs.track_id = t.track_id "
                      "WHERE rs.session_id = ?;";
    sqlite3_stmt* stmt;
    SessionDetails sd = {};

    if(sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, sessionId);

        if(sqlite3_step(stmt) == SQLITE_ROW)
        {
            sd.sessionId = sqlite3_column_int(stmt, 0);
            const char* sessionDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            sd.sessionDate = sessionDate != nullptr ? sessionDate : "";
            sd.trackId = sqlite3_column_int(stmt, 2);
            sd.trackName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            const char* location = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            sd.trackLocation = location != nullptr ? location : "";
            const char* sessionType = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            sd.sessionType = sessionType != nullptr ? sessionType : "";
            const char* weather = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
            sd.weather = weather != nullptr ? weather : "";
            sqlite3_finalize(stmt);
            Logger::getInstance().log(INFO, "SESSION: getSessionDetails success ");
            return sd;
        }
    }
    else
    {
        Logger::getInstance().log(ERROR, sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return sd;
}
