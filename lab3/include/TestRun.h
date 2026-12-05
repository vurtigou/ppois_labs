#pragma once

#include "TestResult.h"

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace gamedev {

class GameBuild;

// Собирает результаты запланированных тестов для одной сборки и считает долю успешных.
class TestRun {
public:
    using Cases = std::map<std::string, GameTestCase>;
    using Results = std::map<std::string, TestResult>;

    // Открывает тестовый прогон для выбранной сборки и набора запланированных тестов.
    TestRun(std::string id, std::shared_ptr<const GameBuild> build, Cases plannedCases, std::chrono::sys_seconds startedAt);

    // Возвращает идентификатор тестового прогона.
    const std::string& id() const noexcept;
    // Возвращает сборку, на которой выполняется прогон.
    const GameBuild& build() const noexcept;
    // Возвращает общий указатель на сборку, которую проверяет этот прогон.
    std::shared_ptr<const GameBuild> buildReference() const noexcept;
    // Возвращает тесты, запланированные для этого прогона.
    const Cases& plannedCases() const noexcept;
    // Возвращает записанные результаты тестов по их идентификаторам.
    const Results& results() const noexcept;
    // Возвращает время начала тестового прогона.
    std::chrono::sys_seconds startedAt() const noexcept;
    // Возвращает время завершения прогона, если он закрыт.
    std::optional<std::chrono::sys_seconds> finishedAt() const noexcept;

    // Записывает первый замер запланированного теста в открытом прогоне и возвращает сохранённый результат.
    const TestResult& recordMeasurement(const std::string& caseId, double value, std::chrono::sys_seconds measuredAt);
    // Проверяет наличие всех результатов и допустимость времени окончания, затем закрывает прогон.
    void finalizeTestRun(std::chrono::sys_seconds onDate);
    // Делит число успешно пройденных тестов на общее число запланированных тестов.
    double calculatePassRatio() const;

private:
    std::string id_;
    std::shared_ptr<const GameBuild> build_;
    Cases plannedCases_;
    Results results_;
    std::chrono::sys_seconds startedAt_;
    std::optional<std::chrono::sys_seconds> finishedAt_;
};

} // namespace gamedev
