#pragma once

#include <string>

namespace weather {

// Основна сутність (1): Погодна станція (Варіант №18)
struct WeatherStation {
    int id = 0;                     // Первинний ключ (PK)
    std::string code;               // Унікальний код станції (напр. "WS-KYIV-01")
    std::string location;           // Населений пункт / локація розміщення
    std::string region;             // Область / регіон
    std::string status;             // Стан ("active", "maintenance", "offline")
    double elevationMeters = 0.0;   // Висота над рівнем моря, м
};

// Залежна сутність (N): Метеорологічне спостереження
struct Observation {
    int id = 0;                               // Первинний ключ (PK)
    int stationId = 0;                        // Зовнішній ключ (FK -> WeatherStation::id)
    std::string recordedAt;                   // Дата і час вимірювання (ISO-рядок)
    double temperatureC = 0.0;                // Температура повітря, °C
    double humidityPct = 0.0;                 // Відносна вологість повітря, %
    double pressureHpa = 0.0;                 // Атмосферний тиск, гПа
    std::string condition;                    // Погодні умови ("clear", "cloudy", "rain", "fog", "snow")
    std::string processingStatus = "Received"; // Стан опрацювання (ЛР №10: Received | Verified | Processed | Invalid)
};

// Нова сутність ЛР №10: Історія переходів станів спостереження в БД
struct ObservationStatusHistory {
    int id = 0;                     // Первинний ключ (PK)
    int observationId = 0;          // Зовнішній ключ (FK -> Observation::id)
    std::string previousStatus;     // Попередній стан
    std::string newStatus;          // Новий стан
    std::string changedAt;          // Час переходу
    std::string comment;            // Причина або коментар переходу
};

// DTO-структура для результату об'єднання таблиць (INNER JOIN)
struct StationObservationRow {
    std::string stationCode;
    std::string location;
    std::string recordedAt;
    double temperatureC = 0.0;
    double humidityPct = 0.0;
    std::string condition;
};

// Результат групування спостережень за типом погодних умов (GROUP BY)
struct ConditionStatsRow {
    std::string condition;
    int observationsCount = 0;
    double avgTemperatureC = 0.0;
};

} // namespace weather
