#include "weather/SQLiteWeatherStationRepository.hpp"

namespace weather {

int SQLiteWeatherStationRepository::add(const WeatherStation& station) {
    return storage_.insert(station);
}

std::optional<WeatherStation> SQLiteWeatherStationRepository::findById(int id) const {
    return storage_.get_optional<WeatherStation>(id);
}

std::vector<WeatherStation> SQLiteWeatherStationRepository::findAll() const {
    return storage_.get_all<WeatherStation>();
}

void SQLiteWeatherStationRepository::update(const WeatherStation& station) {
    storage_.update(station);
}

void SQLiteWeatherStationRepository::remove(int id) {
    storage_.remove<WeatherStation>(id);
}

} // namespace weather
