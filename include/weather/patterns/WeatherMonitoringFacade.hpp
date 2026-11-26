#pragma once

#include "../IWeatherStationRepository.hpp"
#include "../ObservationDataAccess.hpp"
#include "DeviationStrategy.hpp"
#include "ObservationState.hpp"
#include "WeatherObserver.hpp"

#include <chrono>
#include <cmath>
#include <ctime>
#include <functional>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace weather::patterns {

inline std::string currentIsoTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// Додатковий структурний патерн GoF — Facade:
// об'єднує репозиторій, транзакційний доступ до даних, скінченний автомат станів,
// обчислювач відхилень (Strategy) та видавця подій (Observer) за єдиним інтерфейсом.
class WeatherMonitoringFacade {
private:
    IWeatherStationRepository& stationRepo_;
    ObservationDataAccess& obsDataAccess_;
    DeviationCalculator deviationCalculator_;
    WeatherEventPublisher publisher_;
    double normTemperatureC_;
    double allowedTemperatureDeviation_;

    void executeStateTransition(int observationId,
                                const std::function<void(ObservationStateContext&)>& action) {
        auto obsOpt = obsDataAccess_.findObservationById(observationId);
        if (!obsOpt) {
            throw std::runtime_error("Спостереження з id=" + std::to_string(observationId) + " не знайдено.");
        }

        const std::string prevStatus = obsOpt->processingStatus;
        ObservationStateContext context(*obsOpt, createObservationStateFromString(prevStatus));

        // Перевірка допустимості переходу згідно з графом станів
        action(context);

        // Атомарне збереження нового стану та запису в історію у транзакції SQLite
        obsDataAccess_.updateObservationStatusAtomic(
            context.observation(),
            prevStatus,
            currentIsoTimestamp(),
            context.lastComment()
        );

        // Якщо спостереження переведено в стан Invalid — сповіщаємо про виявлену аномалію
        if (context.currentStatus() == "Invalid") {
            auto stationOpt = stationRepo_.findById(context.observation().stationId);
            std::string code = stationOpt ? stationOpt->code : ("STATION-" + std::to_string(context.observation().stationId));
            publisher_.notify(WeatherEvent{
                WeatherEventType::AnomalyDetected,
                code,
                context.observation().id,
                context.observation().temperatureC,
                std::abs(context.observation().temperatureC - normTemperatureC_),
                deviationCalculator_.currentStrategyName(),
                "Переведено в стан 'Invalid': " + context.lastComment()
            });
        }
    }

public:
    WeatherMonitoringFacade(IWeatherStationRepository& stationRepo,
                            ObservationDataAccess& obsDataAccess,
                            std::unique_ptr<IDeviationStrategy> initialStrategy,
                            double normTemperatureC = 0.0,
                            double allowedTemperatureDeviation = 5.0)
        : stationRepo_(stationRepo),
          obsDataAccess_(obsDataAccess),
          deviationCalculator_(std::move(initialStrategy)),
          normTemperatureC_(normTemperatureC),
          allowedTemperatureDeviation_(allowedTemperatureDeviation) {}

    void subscribeObserver(const std::shared_ptr<IWeatherObserver>& observer) {
        publisher_.subscribe(observer);
    }

    void unsubscribeObserver(const std::shared_ptr<IWeatherObserver>& observer) {
        publisher_.unsubscribe(observer);
    }

    void setDeviationStrategy(std::unique_ptr<IDeviationStrategy> strategy) {
        deviationCalculator_.setStrategy(std::move(strategy));
    }

    std::string activeStrategyName() const {
        return deviationCalculator_.currentStrategyName();
    }

    // Реєстрація нового спостереження: збереження в БД -> розрахунок відхилення -> розсилка подій
    int registerObservation(Observation obs) {
        auto stationOpt = stationRepo_.findById(obs.stationId);
        if (!stationOpt) {
            throw std::runtime_error("Погодну станцію з id=" + std::to_string(obs.stationId) + " не знайдено.");
        }

        obs.processingStatus = "Received";
        if (obs.recordedAt.empty()) {
            obs.recordedAt = currentIsoTimestamp();
        }
        int createdId = obsDataAccess_.addObservation(obs);
        obs.id = createdId;

        WeatherMetricParameters params{
            obs.temperatureC,
            normTemperatureC_,
            allowedTemperatureDeviation_
        };
        double deviationValue = deviationCalculator_.calculate(params);

        // Подія 1: Отримання спостереження
        publisher_.notify(WeatherEvent{
            WeatherEventType::ObservationReceived,
            stationOpt->code,
            createdId,
            obs.temperatureC,
            deviationValue,
            deviationCalculator_.currentStrategyName(),
            "Нове вимірювання зареєстровано у БД (початковий стан: Received)"
        });

        // Подія 2: Виявлення аномалії при перевищенні допустимого відхилення
        double rawDeviation = std::abs(obs.temperatureC - normTemperatureC_);
        if (rawDeviation > allowedTemperatureDeviation_) {
            publisher_.notify(WeatherEvent{
                WeatherEventType::AnomalyDetected,
                stationOpt->code,
                createdId,
                obs.temperatureC,
                deviationValue,
                deviationCalculator_.currentStrategyName(),
                "Перевищено допустиме відхилення від нормативу (" +
                    std::to_string(allowedTemperatureDeviation_) + "°C)"
            });
        }

        return createdId;
    }

    void verifyObservation(int observationId) {
        executeStateTransition(observationId, [](ObservationStateContext& ctx) { ctx.verify(); });
    }

    void processObservation(int observationId) {
        executeStateTransition(observationId, [](ObservationStateContext& ctx) { ctx.process(); });
    }

    void markObservationInvalid(int observationId, const std::string& reason) {
        executeStateTransition(observationId, [&](ObservationStateContext& ctx) { ctx.markInvalid(reason); });
    }
};

} // namespace weather::patterns
