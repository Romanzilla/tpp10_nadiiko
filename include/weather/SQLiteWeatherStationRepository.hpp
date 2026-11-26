#pragma once

#include "IWeatherStationRepository.hpp"
#include "Storage.hpp"

namespace weather {

// Конкретна реалізація репозиторію погодної станції поверх sqlite_orm
class SQLiteWeatherStationRepository : public IWeatherStationRepository {
private:
    WeatherStorage& storage_;

public:
    explicit SQLiteWeatherStationRepository(WeatherStorage& storage) noexcept
        : storage_(storage) {}

    int add(const WeatherStation& station) override;
    std::optional<WeatherStation> findById(int id) const override;
    std::vector<WeatherStation> findAll() const override;
    void update(const WeatherStation& station) override;
    void remove(int id) override;
};

} // namespace weather
