# Лабораторна робота №10 — Застосування поведінкових патернів проєктування (Варіант №18)

**Виконавець:** студент ФІТ 3-10 Надійко Роман Олександрович  
**Дисципліна:** Технології прикладного програмування  
**Варіант №18:** Система моніторингу погодних станцій (розширення ЛР №8 на базі `sqlite_orm`)

## 1. Реалізовані патерни проєктування (GoF)
* **State (`include/weather/patterns/ObservationState.hpp`)** — керування життєвим циклом метеорологічного спостереження (`Received` $\rightarrow$ `Verified` $\rightarrow$ `Processed`, окремий стан `Invalid`) із валідацією переходів та атомарним записом історії у таблицю `ObservationStatusHistory` через транзакцію SQLite.
* **Strategy (`include/weather/patterns/DeviationStrategy.hpp`)** — взаємозамінні алгоритми оцінки відхилення показника від нормативу (`AbsoluteDeviationStrategy`, `RelativeDeviationStrategy`, `NormalizedDeviationStrategy`) із можливістю перемикання під час виконання програми.
* **Observer (`include/weather/patterns/WeatherObserver.hpp`)** — система подій (`ObservationReceived`, `AnomalyDetected`) із динамічним підключенням/відключенням незалежних підписників (`StationJournalObserver`, `AlertSystemObserver`) на базі `std::weak_ptr`.
* **Facade (`include/weather/patterns/WeatherMonitoringFacade.hpp`)** — додатковий структурний патерн GoF, що координує репозиторій, ORM-транзакції, скінченний автомат станів, розрахунок відхилень та розсилку подій.

## 2. Збирання та запуск (Linux / Google Colab / Codespaces)
```bash
g++ -std=c++20 -Iinclude src/*.cpp -lsqlite3 -o lab10_app && ./lab10_app
```
