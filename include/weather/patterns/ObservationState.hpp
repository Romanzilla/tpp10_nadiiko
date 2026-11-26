#pragma once

#include "../Models.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace weather::patterns {

class ObservationStateContext;

// Інтерфейс стану метеорологічного спостереження (Варіант 18: Received -> Verified -> Processed | Invalid)
class IObservationState {
public:
    virtual ~IObservationState() = default;
    virtual void verify(ObservationStateContext& context) = 0;
    virtual void process(ObservationStateContext& context) = 0;
    virtual void markInvalid(ObservationStateContext& context, const std::string& reason) = 0;
    virtual std::string name() const = 0;
};

// Контекст скінченного автомата станів (RAII: володіє поточним станом через std::unique_ptr)
class ObservationStateContext {
private:
    Observation observation_;
    std::unique_ptr<IObservationState> state_;
    std::string transitionComment_;

public:
    ObservationStateContext(Observation obs, std::unique_ptr<IObservationState> initialState)
        : observation_(std::move(obs)), state_(std::move(initialState)) {
        if (!state_) {
            throw std::invalid_argument("Початковий стан спостереження не може бути порожнім.");
        }
        observation_.processingStatus = state_->name();
    }

    void setState(std::unique_ptr<IObservationState> newState, const std::string& comment) {
        if (!newState) {
            throw std::invalid_argument("Новий стан спостереження не може бути порожнім.");
        }
        state_ = std::move(newState);
        observation_.processingStatus = state_->name();
        transitionComment_ = comment;
    }

    void verify() { state_->verify(*this); }
    void process() { state_->process(*this); }
    void markInvalid(const std::string& reason) { state_->markInvalid(*this, reason); }

    std::string currentStatus() const { return state_->name(); }
    const std::string& lastComment() const noexcept { return transitionComment_; }
    const Observation& observation() const noexcept { return observation_; }
};

// Стан 4 (окремий): Некоректне спостереження (термінальний стан)
class InvalidObservationState final : public IObservationState {
public:
    void verify(ObservationStateContext&) override {
        throw std::logic_error("Недопустимий перехід: спостереження у стані 'Invalid' не може бути перевірене.");
    }
    void process(ObservationStateContext&) override {
        throw std::logic_error("Недопустимий перехід: спостереження у стані 'Invalid' не може бути опрацьоване.");
    }
    void markInvalid(ObservationStateContext&, const std::string&) override {
        throw std::logic_error("Спостереження вже перебуває у стані 'Invalid'.");
    }
    std::string name() const override { return "Invalid"; }
};

// Стан 3: Опрацьоване спостереження (термінальний стан)
class ProcessedObservationState final : public IObservationState {
public:
    void verify(ObservationStateContext&) override {
        throw std::logic_error("Недопустимий перехід: спостереження вже опрацьоване ('Processed').");
    }
    void process(ObservationStateContext&) override {
        throw std::logic_error("Повторне опрацювання спостереження у стані 'Processed' заборонене.");
    }
    void markInvalid(ObservationStateContext&, const std::string&) override {
        throw std::logic_error("Недопустимий перехід: вже опрацьоване спостереження не можна позначити як 'Invalid'.");
    }
    std::string name() const override { return "Processed"; }
};

// Стан 2: Перевірене спостереження (дозволені переходи -> Processed або -> Invalid)
class VerifiedObservationState final : public IObservationState {
public:
    void verify(ObservationStateContext&) override {
        throw std::logic_error("Спостереження вже перебуває у стані 'Verified'.");
    }
    void process(ObservationStateContext& context) override {
        context.setState(std::make_unique<ProcessedObservationState>(),
                         "Дані агреговано та передано до метеоархіву");
    }
    void markInvalid(ObservationStateContext& context, const std::string& reason) override {
        context.setState(std::make_unique<InvalidObservationState>(),
                         reason.empty() ? "Відхилено на етапі контролю якості" : reason);
    }
    std::string name() const override { return "Verified"; }
};

// Стан 1: Отримане спостереження (початковий стан; дозволені переходи -> Verified або -> Invalid)
class ReceivedObservationState final : public IObservationState {
public:
    void verify(ObservationStateContext& context) override {
        context.setState(std::make_unique<VerifiedObservationState>(),
                         "Первинну перевірку діапазону значень пройдено");
    }
    void process(ObservationStateContext&) override {
        throw std::logic_error("Недопустимий перехід: неможливо опрацювати ('Processed') неперевірене спостереження ('Received').");
    }
    void markInvalid(ObservationStateContext& context, const std::string& reason) override {
        context.setState(std::make_unique<InvalidObservationState>(),
                         reason.empty() ? "Аномальні показники датчика під час первинного прийому" : reason);
    }
    std::string name() const override { return "Received"; }
};

// Відновлення об'єкта стану за рядковим атрибутом із БД
inline std::unique_ptr<IObservationState> createObservationStateFromString(const std::string& status) {
    if (status == "Received")  return std::make_unique<ReceivedObservationState>();
    if (status == "Verified")  return std::make_unique<VerifiedObservationState>();
    if (status == "Processed") return std::make_unique<ProcessedObservationState>();
    if (status == "Invalid")   return std::make_unique<InvalidObservationState>();
    throw std::invalid_argument("Невідомий статус спостереження у БД: " + status);
}

} // namespace weather::patterns
