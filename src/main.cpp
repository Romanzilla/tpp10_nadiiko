#include "weather/Models.hpp"
#include "weather/ObservationDataAccess.hpp"
#include "weather/SQLiteWeatherStationRepository.hpp"
#include "weather/Storage.hpp"
#include "weather/patterns/WeatherMonitoringFacade.hpp"
#include "../tests/Lab10Tests.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>

int main() {
    using namespace weather;
    using namespace weather::patterns;

    const std::string dbPath = "weather_lab10.db";
    std::filesystem::remove(dbPath);

    std::cout << "====================================================================\n";
    std::cout << " Лабораторна робота №10: Застосування поведінкових патернів (C++20)\n";
    std::cout << " Варіант №18: Система моніторингу погодних станцій\n";
    std::cout << "====================================================================\n";

    try {
        // 1. Ініціалізація БД та репозиторіїв із ЛР №8 (зі збереженням сутностей і зв'язків)
        auto storage = initializeStorage(dbPath);
        SQLiteWeatherStationRepository stationRepo(storage);
        ObservationDataAccess obsAccess(storage);

        int kyivId = stationRepo.add(WeatherStation{0, "WS-KYIV-01", "Київ, Дарниця", "Київська обл.", "active", 179.0});
        int rivneId = stationRepo.add(WeatherStation{0, "WS-RIVNE-02", "Рівне, Центр", "Рівненська обл.", "active", 195.0});

        // 2. Ініціалізація фасаду (Facade) із початковою стратегією (NormalizedDeviationStrategy)
        // Нормативна температура: -1.0°C, допустиме відхилення: 5.0°C
        WeatherMonitoringFacade facade(
            stationRepo,
            obsAccess,
            std::make_unique<NormalizedDeviationStrategy>(),
            -1.0,
            5.0
        );

        // 3. Підключення підписників (Observer)
        auto journalObserver = std::make_shared<StationJournalObserver>(true);
        auto alertObserver = std::make_shared<AlertSystemObserver>(true);
        facade.subscribeObserver(journalObserver);
        facade.subscribeObserver(alertObserver);

        std::cout << "\n--- Етап 1: Реєстрація спостережень (Strategy + Observer + ORM) ---\n";
        int obs1 = facade.registerObservation(Observation{0, kyivId, "2026-11-26 09:00", -2.5, 84.0, 1016.0, "cloudy"});
        int obs2 = facade.registerObservation(Observation{0, rivneId, "2026-11-26 09:15", -11.5, 93.0, 1007.5, "snow"});

        // Динамічна зміна стратегії обчислення відхилення під час виконання програми
        std::cout << "\n--- Етап 2: Динамічна зміна алгоритму Strategy на AbsoluteDeviation ---\n";
        facade.setDeviationStrategy(std::make_unique<AbsoluteDeviationStrategy>());
        int obs3 = facade.registerObservation(Observation{0, kyivId, "2026-11-26 10:00", -45.0, 15.0, 960.0, "snow"});

        // Відключення одного з підписників
        std::cout << "\n--- Етап 3: Відключення AlertSystemObserver (unsubscribe) ---\n";
        facade.unsubscribeObserver(alertObserver);
        facade.registerObservation(Observation{0, rivneId, "2026-11-26 10:30", -9.0, 90.0, 1009.0, "snow"});

        // 4. Керування станами спостережень (State) та транзакційне збереження історії у БД
        std::cout << "\n--- Етап 4: Керування станами Observation (State + SQLite Transaction) ---\n";
        try {
            std::cout << "Спроба забороненого переходу obs #" << obs1 << " (Received -> Processed): ";
            facade.processObservation(obs1);
        } catch (const std::logic_error& ex) {
            std::cout << "БЛОКОВАНО (" << ex.what() << ")\n";
        }

        facade.verifyObservation(obs1);
        facade.processObservation(obs1);
        std::cout << "Спостереження #" << obs1 << " пройшло шлях Received -> Verified -> Processed.\n";

        facade.verifyObservation(obs2);
        facade.processObservation(obs2);
        std::cout << "Спостереження #" << obs2 << " пройшло шлях Received -> Verified -> Processed.\n";

        facade.markObservationInvalid(obs3, "Критичний вихід температури (-45.0°C) за межі фізичного діапазону");
        std::cout << "Спостереження #" << obs3 << " переведено у стан Invalid.\n";

        // Виведення історії переходів станів із таблиці ObservationStatusHistory
        std::cout << "\n--- Етап 5: Історія переходів станів із таблиці ObservationStatusHistory ---\n";
        for (int id : {obs1, obs2, obs3}) {
            auto obs = obsAccess.findObservationById(id);
            std::cout << "Спостереження #" << id << " (поточний статус у БД: "
                      << (obs ? obs->processingStatus : "?") << "):\n";
            for (const auto& h : obsAccess.getStatusHistory(id)) {
                std::cout << "   [" << h.changedAt << "] " << h.previousStatus
                          << " -> " << h.newStatus << " (" << h.comment << ")\n";
            }
        }

        // Перевірка збереження аналітики з ЛР №8
        std::cout << "\n--- Етап 6: Перевірка сумісності з аналітикою ЛР №8 (INNER JOIN) ---\n";
        std::cout << std::fixed << std::setprecision(2);
        for (const auto& row : obsAccess.getJoinedStationObservations(3)) {
            std::cout << "   [" << row.stationCode << "] " << row.location
                      << " | " << row.recordedAt << " | T=" << row.temperatureC << "°C\n";
        }

        // 5. Запуск модульних тестів
        tests::runAllLab10Tests();

    } catch (const std::exception& ex) {
        std::cerr << "Помилка виконання: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
