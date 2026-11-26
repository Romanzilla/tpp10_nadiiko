#pragma once

#include "Models.hpp"
#include <optional>
#include <string>

namespace weather {

// Завдання 2: Реалізація базових операцій (INSERT та SELECT за id) напряму через SQLite C API
class RawSqliteComparison {
public:
    static int addStationRaw(const std::string& dbPath, const WeatherStation& station);
    static std::optional<WeatherStation> findStationByIdRaw(const std::string& dbPath, int id);
};

} // namespace weather
