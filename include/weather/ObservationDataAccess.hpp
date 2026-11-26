#pragma once

#include "Models.hpp"
#include "Storage.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace weather {

// Компонент доступу до залежної сутності Observation, аналітичних запитів і транзакцій
class ObservationDataAccess {
private:
    WeatherStorage& storage_;

public:
    explicit ObservationDataAccess(WeatherStorage& storage) noexcept
        : storage_(storage) {}

    // Базове додавання, пошук та підрахунок спостережень
    int addObservation(const Observation& observation);
    std::optional<Observation> findObservationById(int id) const;
    std::vector<Observation> getAllObservations() const;

    // ЛР №10: Атомарне оновлення стану спостереження та запис в історію у транзакції SQLite
    void updateObservationStatusAtomic(const Observation& updatedObservation,
                                       const std::string& previousStatus,
                                       const std::string& changedAt,
                                       const std::string& comment);
    std::vector<ObservationStatusHistory> getStatusHistory(int observationId) const;

    // Завдання 5.1 (ЛР №8): Фільтрація
    std::vector<Observation> findByMaxTempAndCondition(double maxTempC, const std::string& condition) const;

    // Завдання 5.2 (ЛР №8): Сортування та обмеження
    std::vector<Observation> getColdestObservations(std::size_t maxRows) const;

    // Завдання 5.3 (ЛР №8): Агрегація та групування
    int countTotalObservations() const;
    double getAverageTemperature() const;
    double getTemperatureSum() const;
    std::vector<ConditionStatsRow> getStatsByCondition() const;

    // Завдання 5.4 (ЛР №8): Об'єднання таблиць (INNER JOIN)
    std::vector<StationObservationRow> getJoinedStationObservations(std::size_t maxRows) const;

    // Завдання 6 (ЛР №8): Транзакції реєстрації станції
    int registerStationWithInitialObservation(const WeatherStation& station, Observation initialObs);
    void registerStationWithInvalidObservationRollback(const WeatherStation& station);
    void registerStationWithInvalidObservationNoTransaction(const WeatherStation& station);
};

} // namespace weather
