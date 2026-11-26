#pragma once

#include "Models.hpp"
#include <optional>
#include <vector>

namespace weather {

// Абстрактний інтерфейс репозиторію для основної сутності WeatherStation
class IWeatherStationRepository {
public:
    virtual ~IWeatherStationRepository() = default;

    virtual int add(const WeatherStation& station) = 0;
    virtual std::optional<WeatherStation> findById(int id) const = 0;
    virtual std::vector<WeatherStation> findAll() const = 0;
    virtual void update(const WeatherStation& station) = 0;
    virtual void remove(int id) = 0;
};

} // namespace weather
