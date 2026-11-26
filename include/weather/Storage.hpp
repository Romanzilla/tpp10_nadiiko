#pragma once

#include "Models.hpp"
#include <sqlite3.h>
#include <sqlite_orm/sqlite_orm.h>
#include <string>

namespace weather {

inline auto makeWeatherStorage(const std::string& dbPath) {
    using namespace sqlite_orm;
    return make_storage(
        dbPath,
        make_table(
            "WeatherStation",
            make_column("id", &WeatherStation::id, primary_key().autoincrement()),
            make_column("code", &WeatherStation::code, unique()),
            make_column("location", &WeatherStation::location),
            make_column("region", &WeatherStation::region),
            make_column("status", &WeatherStation::status),
            make_column("elevation_meters", &WeatherStation::elevationMeters)
        ),
        make_table(
            "Observation",
            make_column("id", &Observation::id, primary_key().autoincrement()),
            make_column("station_id", &Observation::stationId),
            make_column("recorded_at", &Observation::recordedAt),
            make_column("temperature_c", &Observation::temperatureC),
            make_column("humidity_pct", &Observation::humidityPct),
            make_column("pressure_hpa", &Observation::pressureHpa),
            make_column("condition", &Observation::condition),
            make_column("processing_status", &Observation::processingStatus),
            foreign_key(&Observation::stationId).references(&WeatherStation::id)
        ),
        make_table(
            "ObservationStatusHistory",
            make_column("id", &ObservationStatusHistory::id, primary_key().autoincrement()),
            make_column("observation_id", &ObservationStatusHistory::observationId),
            make_column("previous_status", &ObservationStatusHistory::previousStatus),
            make_column("new_status", &ObservationStatusHistory::newStatus),
            make_column("changed_at", &ObservationStatusHistory::changedAt),
            make_column("comment", &ObservationStatusHistory::comment),
            foreign_key(&ObservationStatusHistory::observationId).references(&Observation::id)
        )
    );
}

using WeatherStorage = decltype(makeWeatherStorage(""));

inline WeatherStorage initializeStorage(const std::string& dbPath) {
    auto storage = makeWeatherStorage(dbPath);
    storage.on_open = [](sqlite3* db) {
        sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    };
    storage.sync_schema();
    return storage;
}

} // namespace weather
