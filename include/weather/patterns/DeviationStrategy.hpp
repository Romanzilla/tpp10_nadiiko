#pragma once

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace weather::patterns {

// Вхідні параметри для розрахунку відхилення погодного показника від нормативу (Варіант 18)
struct WeatherMetricParameters {
    double currentValue = 0.0;      // Поточне виміряне значення
    double normValue = 0.0;         // Нормативне значення показника
    double allowedDeviation = 1.0;  // Допустиме відхилення від нормативу
};

// Інтерфейс стратегії обчислення відхилення погодного показника
class IDeviationStrategy {
public:
    virtual ~IDeviationStrategy() = default;
    virtual double calculate(const WeatherMetricParameters& params) const = 0;
    virtual std::string name() const = 0;
};

// Алгоритм 1: Абсолютне відхилення |x_curr - x_norm|
class AbsoluteDeviationStrategy final : public IDeviationStrategy {
public:
    double calculate(const WeatherMetricParameters& params) const override {
        return std::abs(params.currentValue - params.normValue);
    }
    std::string name() const override { return "AbsoluteDeviation"; }
};

// Алгоритм 2: Відносне відхилення |x_curr - x_norm| / |x_norm|
class RelativeDeviationStrategy final : public IDeviationStrategy {
public:
    double calculate(const WeatherMetricParameters& params) const override {
        if (std::abs(params.normValue) < 1e-9) {
            throw std::invalid_argument("Нормативне значення не може дорівнювати нулю для відносного відхилення.");
        }
        return std::abs(params.currentValue - params.normValue) / std::abs(params.normValue);
    }
    std::string name() const override { return "RelativeDeviation"; }
};

// Алгоритм 3: Нормоване відхилення |x_curr - x_norm| / allowedDeviation
class NormalizedDeviationStrategy final : public IDeviationStrategy {
public:
    double calculate(const WeatherMetricParameters& params) const override {
        if (params.allowedDeviation <= 0.0) {
            throw std::invalid_argument("Допустиме відхилення повинно бути строго більшим за нуль.");
        }
        return std::abs(params.currentValue - params.normValue) / params.allowedDeviation;
    }
    std::string name() const override { return "NormalizedDeviation"; }
};

// Контекст стратегії: дозволяє динамічно змінювати алгоритм розрахунку під час виконання програми
class DeviationCalculator {
private:
    std::unique_ptr<IDeviationStrategy> strategy_;

public:
    explicit DeviationCalculator(std::unique_ptr<IDeviationStrategy> initialStrategy)
        : strategy_(std::move(initialStrategy)) {
        if (!strategy_) {
            throw std::invalid_argument("Початкова стратегія не може бути nullptr.");
        }
    }

    void setStrategy(std::unique_ptr<IDeviationStrategy> newStrategy) {
        if (!newStrategy) {
            throw std::invalid_argument("Нова стратегія не може бути nullptr.");
        }
        strategy_ = std::move(newStrategy);
    }

    double calculate(const WeatherMetricParameters& params) const {
        return strategy_->calculate(params);
    }

    std::string currentStrategyName() const {
        return strategy_->name();
    }
};

} // namespace weather::patterns
