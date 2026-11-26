#pragma once

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace weather::patterns {

// Два типи подій предметної області (Варіант 18)
enum class WeatherEventType {
    ObservationReceived, // Отримання спостереження
    AnomalyDetected      // Виявлення аномалії (перевищення допустимого відхилення)
};

struct WeatherEvent {
    WeatherEventType type;
    std::string stationCode;
    int observationId = 0;
    double temperatureC = 0.0;
    double deviationMetric = 0.0;
    std::string strategyUsed;
    std::string details;
};

// Інтерфейс спостерігача
class IWeatherObserver {
public:
    virtual ~IWeatherObserver() = default;
    virtual void onWeatherEvent(const WeatherEvent& event) = 0;
};

// Видавець подій (зберігає підписників через std::weak_ptr для безпечного керування часом життя)
class WeatherEventPublisher {
private:
    std::vector<std::weak_ptr<IWeatherObserver>> subscribers_;

public:
    void subscribe(const std::shared_ptr<IWeatherObserver>& observer) {
        if (!observer) return;
        for (const auto& weakSub : subscribers_) {
            if (auto locked = weakSub.lock(); locked && locked == observer) {
                return; // Підписник уже зареєстрований
            }
        }
        subscribers_.push_back(observer);
    }

    void unsubscribe(const std::shared_ptr<IWeatherObserver>& observer) {
        std::erase_if(subscribers_, [&](const std::weak_ptr<IWeatherObserver>& item) {
            auto locked = item.lock();
            return !locked || locked == observer;
        });
    }

    void notify(const WeatherEvent& event) {
        std::erase_if(subscribers_, [](const std::weak_ptr<IWeatherObserver>& item) {
            return item.expired();
        });
        for (const auto& weakSub : subscribers_) {
            if (auto observer = weakSub.lock()) {
                observer->onWeatherEvent(event);
            }
        }
    }

    std::size_t activeCount() const {
        return static_cast<std::size_t>(std::count_if(
            subscribers_.begin(), subscribers_.end(),
            [](const std::weak_ptr<IWeatherObserver>& item) { return !item.expired(); }
        ));
    }
};

// Підписник 1: Журнал станції (реєструє всі події отримання даних та аномалій)
class StationJournalObserver final : public IWeatherObserver {
private:
    std::vector<std::string> journalRecords_;
    bool verboseConsole_;

public:
    explicit StationJournalObserver(bool verboseConsole = true) noexcept
        : verboseConsole_(verboseConsole) {}

    void onWeatherEvent(const WeatherEvent& event) override {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        const char* tag = (event.type == WeatherEventType::ObservationReceived)
                              ? "[ЖУРНАЛ][ОТРИМАНО]"
                              : "[ЖУРНАЛ][АНОМАЛІЯ]";
        oss << tag << " Станція " << event.stationCode
            << " | Спостереження #" << event.observationId
            << " | T=" << event.temperatureC << "°C"
            << " | Відхилення(" << event.strategyUsed << ")=" << event.deviationMetric
            << " | " << event.details;

        std::string record = oss.str();
        journalRecords_.push_back(record);
        if (verboseConsole_) {
            std::cout << "   " << record << '\n';
        }
    }

    const std::vector<std::string>& records() const noexcept { return journalRecords_; }
};

// Підписник 2: Система попереджень (реагує лише на події виявлення аномалій)
class AlertSystemObserver final : public IWeatherObserver {
private:
    std::vector<std::string> activeAlerts_;
    bool verboseConsole_;

public:
    explicit AlertSystemObserver(bool verboseConsole = true) noexcept
        : verboseConsole_(verboseConsole) {}

    void onWeatherEvent(const WeatherEvent& event) override {
        if (event.type != WeatherEventType::AnomalyDetected) {
            return;
        }
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "[СИСТЕМА ПОПЕРЕДЖЕНЬ][ТРИВОГА] Станція " << event.stationCode
            << " (спостереження #" << event.observationId << "): T=" << event.temperatureC
            << "°C, відхилення=" << event.deviationMetric << " — " << event.details;

        std::string alert = oss.str();
        activeAlerts_.push_back(alert);
        if (verboseConsole_) {
            std::cout << "   " << alert << '\n';
        }
    }

    const std::vector<std::string>& alerts() const noexcept { return activeAlerts_; }
};

} // namespace weather::patterns
