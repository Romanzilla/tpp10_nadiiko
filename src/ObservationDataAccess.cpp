#include "weather/ObservationDataAccess.hpp"
#include <stdexcept>

namespace weather {

int ObservationDataAccess::addObservation(const Observation& observation) {
    return storage_.insert(observation);
}

std::optional<Observation> ObservationDataAccess::findObservationById(int id) const {
    return storage_.get_optional<Observation>(id);
}

std::vector<Observation> ObservationDataAccess::getAllObservations() const {
    return storage_.get_all<Observation>();
}

void ObservationDataAccess::updateObservationStatusAtomic(
    const Observation& updatedObservation,
    const std::string& previousStatus,
    const std::string& changedAt,
    const std::string& comment) {
    storage_.transaction([&]() {
        auto existing = storage_.get_optional<Observation>(updatedObservation.id);
        if (!existing) {
            throw std::runtime_error("Спостереження з id=" + std::to_string(updatedObservation.id) + " не знайдено у БД.");
        }

        storage_.update(updatedObservation);

        ObservationStatusHistory historyEntry{
            0,
            updatedObservation.id,
            previousStatus,
            updatedObservation.processingStatus,
            changedAt,
            comment
        };
        storage_.insert(historyEntry);
        return true;
    });
}

std::vector<ObservationStatusHistory> ObservationDataAccess::getStatusHistory(int observationId) const {
    using namespace sqlite_orm;
    return storage_.get_all<ObservationStatusHistory>(
        where(c(&ObservationStatusHistory::observationId) == observationId),
        order_by(&ObservationStatusHistory::id).asc()
    );
}

std::vector<Observation> ObservationDataAccess::findByMaxTempAndCondition(
    double maxTempC,
    const std::string& condition) const {
    using namespace sqlite_orm;
    return storage_.get_all<Observation>(
        where(c(&Observation::temperatureC) < maxTempC && c(&Observation::condition) == condition),
        order_by(&Observation::recordedAt).asc()
    );
}

std::vector<Observation> ObservationDataAccess::getColdestObservations(std::size_t maxRows) const {
    using namespace sqlite_orm;
    return storage_.get_all<Observation>(
        order_by(&Observation::temperatureC).asc(),
        limit(static_cast<int>(maxRows))
    );
}

int ObservationDataAccess::countTotalObservations() const {
    return storage_.count<Observation>();
}

double ObservationDataAccess::getAverageTemperature() const {
    return storage_.avg(&Observation::temperatureC);
}

double ObservationDataAccess::getTemperatureSum() const {
    auto sumPtr = storage_.sum(&Observation::temperatureC);
    return sumPtr ? *sumPtr : 0.0;
}

std::vector<ConditionStatsRow> ObservationDataAccess::getStatsByCondition() const {
    using namespace sqlite_orm;
    auto rows = storage_.select(
        columns(&Observation::condition, count(&Observation::id), avg(&Observation::temperatureC)),
        group_by(&Observation::condition),
        order_by(count(&Observation::id)).desc()
    );

    std::vector<ConditionStatsRow> result;
    result.reserve(rows.size());
    for (const auto& [cond, cnt, avgVal] : rows) {
        result.push_back(ConditionStatsRow{cond, cnt, avgVal});
    }
    return result;
}

std::vector<StationObservationRow> ObservationDataAccess::getJoinedStationObservations(std::size_t maxRows) const {
    using namespace sqlite_orm;
    auto rows = storage_.select(
        columns(&WeatherStation::code,
                &WeatherStation::location,
                &Observation::recordedAt,
                &Observation::temperatureC,
                &Observation::humidityPct,
                &Observation::condition),
        inner_join<WeatherStation>(on(c(&Observation::stationId) == &WeatherStation::id)),
        order_by(&Observation::recordedAt).desc(),
        limit(static_cast<int>(maxRows))
    );

    std::vector<StationObservationRow> result;
    result.reserve(rows.size());
    for (const auto& [code, loc, dt, temp, hum, cond] : rows) {
        result.push_back(StationObservationRow{code, loc, dt, temp, hum, cond});
    }
    return result;
}

int ObservationDataAccess::registerStationWithInitialObservation(
    const WeatherStation& station,
    Observation initialObs) {
    int createdStationId = 0;
    storage_.transaction([&]() {
        createdStationId = storage_.insert(station);
        initialObs.stationId = createdStationId;
        storage_.insert(initialObs);
        return true;
    });
    return createdStationId;
}

void ObservationDataAccess::registerStationWithInvalidObservationRollback(const WeatherStation& station) {
    storage_.transaction([&]() {
        storage_.insert(station);
        Observation brokenObs{0, 999999, "2026-11-25 18:00", -2.5, 85.0, 1012.0, "snow", "Received"};
        storage_.insert(brokenObs);
        return true;
    });
}

void ObservationDataAccess::registerStationWithInvalidObservationNoTransaction(const WeatherStation& station) {
    storage_.insert(station);
    Observation brokenObs{0, 999999, "2026-11-25 18:05", -3.0, 88.0, 1011.0, "fog", "Received"};
    storage_.insert(brokenObs);
}

} // namespace weather
