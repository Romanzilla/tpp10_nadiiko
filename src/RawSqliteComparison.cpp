#include "weather/RawSqliteComparison.hpp"
#include <sqlite3.h>
#include <stdexcept>

namespace weather {

int RawSqliteComparison::addStationRaw(const std::string& dbPath, const WeatherStation& station) {
    sqlite3* db = nullptr;
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::string err = db ? sqlite3_errmsg(db) : "Cannot allocate sqlite3 handle";
        if (db) sqlite3_close(db);
        throw std::runtime_error("SQLite C API open error: " + err);
    }

    const char* sql =
        "INSERT INTO WeatherStation (code, location, region, status, elevation_meters) "
        "VALUES (?1, ?2, ?3, ?4, ?5);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db);
        sqlite3_close(db);
        throw std::runtime_error("SQLite C API prepare error: " + err);
    }

    // Ручна прив'язка параметрів до підготовленого запиту
    sqlite3_bind_text(stmt, 1, station.code.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, station.location.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, station.region.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, station.status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 5, station.elevationMeters);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        throw std::runtime_error("SQLite C API step error: " + err);
    }

    int insertedId = static_cast<int>(sqlite3_last_insert_rowid(db));
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return insertedId;
}

std::optional<WeatherStation> RawSqliteComparison::findStationByIdRaw(const std::string& dbPath, int id) {
    sqlite3* db = nullptr;
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::string err = db ? sqlite3_errmsg(db) : "Cannot allocate sqlite3 handle";
        if (db) sqlite3_close(db);
        throw std::runtime_error("SQLite C API open error: " + err);
    }

    const char* sql =
        "SELECT id, code, location, region, status, elevation_meters "
        "FROM WeatherStation WHERE id = ?1;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db);
        sqlite3_close(db);
        throw std::runtime_error("SQLite C API prepare error: " + err);
    }

    sqlite3_bind_int(stmt, 1, id);

    std::optional<WeatherStation> result = std::nullopt;
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        // Ручне читання та перетворення кожного стовпця
        WeatherStation ws;
        ws.id = sqlite3_column_int(stmt, 0);
        const unsigned char* cCode = sqlite3_column_text(stmt, 1);
        const unsigned char* cLoc  = sqlite3_column_text(stmt, 2);
        const unsigned char* cReg  = sqlite3_column_text(stmt, 3);
        const unsigned char* cStat = sqlite3_column_text(stmt, 4);
        ws.code = cCode ? reinterpret_cast<const char*>(cCode) : "";
        ws.location = cLoc ? reinterpret_cast<const char*>(cLoc) : "";
        ws.region = cReg ? reinterpret_cast<const char*>(cReg) : "";
        ws.status = cStat ? reinterpret_cast<const char*>(cStat) : "";
        ws.elevationMeters = sqlite3_column_double(stmt, 5);
        result = ws;
    } else if (rc != SQLITE_DONE) {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        throw std::runtime_error("SQLite C API select error: " + err);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return result;
}

} // namespace weather
