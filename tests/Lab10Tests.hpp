#pragma once

#include "../include/weather/SQLiteWeatherStationRepository.hpp"
#include "../include/weather/patterns/WeatherMonitoringFacade.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace weather::tests {

inline void runAllLab10Tests() {
    using namespace weather;
    using namespace weather::patterns;

    std::cout << "\n====================================================================\n";
    std::cout << " ЗАПУСК МОДУЛЬНИХ ТЕСТІВ ЛР №10 (Варіант 18: Погодні станції)\n";
    std::cout << "====================================================================\n";

    // Тестова in-memory БД SQLite
    auto storage = initializeStorage(":memory:");
    SQLiteWeatherStationRepository stationRepo(storage);
    ObservationDataAccess obsAccess(storage);

    int stId = stationRepo.add(WeatherStation{0, "WS-TEST-01", "Київ, Дарниця", "Київська обл.", "active", 179.0});

    // --- Тест 1: Патерн Strategy (3 алгоритми + заміна під час виконання) ---
    {
        // Поточне = -4.0°C, норматив = -1.0°C, допустиме відхилення = 5.0°C -> |diff| = 3.0
        WeatherMetricParameters params{-4.0, -1.0, 5.0};

        DeviationCalculator calc(std::make_unique<AbsoluteDeviationStrategy>());
        assert(std::abs(calc.calculate(params) - 3.0) < 1e-6);

        calc.setStrategy(std::make_unique<RelativeDeviationStrategy>());
        assert(std::abs(calc.calculate(params) - 3.0) < 1e-6); // |3.0| / |-1.0| = 3.0

        WeatherMetricParameters params2{15.0, 20.0, 5.0}; // |diff| = 5.0
        assert(std::abs(calc.calculate(params2) - 0.25) < 1e-6); // 5.0 / 20.0 = 0.25

        calc.setStrategy(std::make_unique<NormalizedDeviationStrategy>());
        assert(std::abs(calc.calculate(params) - 0.6) < 1e-6); // 3.0 / 5.0 = 0.6

        std::cout << "[  OK  ] Тест 1 (Strategy): 3 алгоритми та заміна під час виконання працюють коректно.\n";
    }

    // --- Тест 2: Патерн Observer (2 події, 2 підписники, subscribe / unsubscribe) ---
    {
        WeatherMonitoringFacade facade(
            stationRepo, obsAccess,
            std::make_unique<NormalizedDeviationStrategy>(),
            -1.0, // норматив -1.0°C
            5.0   // допустиме відхилення 5.0°C
        );

        auto journal = std::make_shared<StationJournalObserver>(false);
        auto alerts = std::make_shared<AlertSystemObserver>(false);

        facade.subscribeObserver(journal);
        facade.subscribeObserver(alerts);

        // Штатне вимірювання (-2.5°C -> відхилення 1.5 <= 5.0): спрацьовує лише журнал
        int idNormal = facade.registerObservation(Observation{0, stId, "2026-11-26 10:00", -2.5, 82.0, 1015.0, "cloudy"});
        assert(journal->records().size() == 1);
        assert(alerts->alerts().empty());

        // Аномальне вимірювання (-14.5°C -> відхилення 13.5 > 5.0): спрацьовують обидва підписники
        int idAnomaly = facade.registerObservation(Observation{0, stId, "2026-11-26 11:00", -14.5, 95.0, 1004.0, "snow"});
        assert(journal->records().size() == 3); // +1 ObservationReceived + 1 AnomalyDetected
        assert(alerts->alerts().size() == 1);
        (void)idNormal;
        (void)idAnomaly;

        // Відключення системи попереджень (unsubscribe)
        facade.unsubscribeObserver(alerts);
        facade.registerObservation(Observation{0, stId, "2026-11-26 12:00", -16.0, 96.0, 1002.0, "snow"});
        assert(journal->records().size() == 5);
        assert(alerts->alerts().size() == 1); // Нових сповіщень немає після відписки

        std::cout << "[  OK  ] Тест 2 (Observer): підписка, фільтрація подій та відписка підтверджені.\n";
    }

    // --- Тест 3: Патерн State + контроль переходів + транзакційна історія в SQLite ---
    {
        WeatherMonitoringFacade facade(
            stationRepo, obsAccess,
            std::make_unique<AbsoluteDeviationStrategy>(),
            -1.0, 5.0
        );

        int obsId1 = facade.registerObservation(Observation{0, stId, "2026-11-26 13:00", -1.8, 80.0, 1016.0, "clear"});

        // 3.1. Спроба забороненого переходу Received -> Processed напряму має викидати виняток
        bool forbiddenBlocked = false;
        try {
            facade.processObservation(obsId1);
        } catch (const std::logic_error&) {
            forbiddenBlocked = true;
        }
        assert(forbiddenBlocked);
        assert(obsAccess.findObservationById(obsId1)->processingStatus == "Received");
        assert(obsAccess.getStatusHistory(obsId1).empty());

        // 3.2. Послідовні дозволені переходи: Received -> Verified -> Processed
        facade.verifyObservation(obsId1);
        assert(obsAccess.findObservationById(obsId1)->processingStatus == "Verified");

        facade.processObservation(obsId1);
        assert(obsAccess.findObservationById(obsId1)->processingStatus == "Processed");

        // Перевірка історії переходів у БД
        auto history1 = obsAccess.getStatusHistory(obsId1);
        assert(history1.size() == 2);
        assert(history1[0].previousStatus == "Received" && history1[0].newStatus == "Verified");
        assert(history1[1].previousStatus == "Verified" && history1[1].newStatus == "Processed");

        // 3.3. Повторне опрацювання термінального стану Processed заборонене
        bool terminalBlocked = false;
        try {
            facade.markObservationInvalid(obsId1, "Пізня спроба");
        } catch (const std::logic_error&) {
            terminalBlocked = true;
        }
        assert(terminalBlocked);

        // 3.4. Перехід у стан Invalid (Received -> Invalid) та блокування подальших змін
        int obsId2 = facade.registerObservation(Observation{0, stId, "2026-11-26 14:00", -99.9, 10.0, 950.0, "snow"});
        facade.markObservationInvalid(obsId2, "Некоректні показання термодатчика (-99.9°C)");
        assert(obsAccess.findObservationById(obsId2)->processingStatus == "Invalid");

        bool invalidLocked = false;
        try {
            facade.verifyObservation(obsId2);
        } catch (const std::logic_error&) {
            invalidLocked = true;
        }
        assert(invalidLocked);

        auto history2 = obsAccess.getStatusHistory(obsId2);
        assert(history2.size() == 1);
        assert(history2[0].previousStatus == "Received" && history2[0].newStatus == "Invalid");

        std::cout << "[  OK  ] Тест 3 (State + SQLite Transactions): переходи та історія у БД перевірені.\n";
    }

    std::cout << "--------------------------------------------------------------------\n";
    std::cout << " Підсумок: УСІ МОДУЛЬНІ ТЕСТИ (3/3 НАБОРИ) ПРОЙДЕНО УСПІШНО!\n";
    std::cout << "====================================================================\n";
}

} // namespace weather::tests
