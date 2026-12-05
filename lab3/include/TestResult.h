#pragma once

#include "GameTestCase.h"

#include <chrono>
#include <optional>

namespace gamedev {

// Хранит замер, итог теста и величину отклонения от допустимой границы.
class TestResult {
public:
    struct BaselineDifference {
        double valueChange;
        bool outcomeChanged;
    };

    struct NormalizedDeviation {
        double absolute;
        std::optional<double> relative;
    };

    // Сопоставляет измерение с границами теста и сохраняет результат вместе со временем замера.
    TestResult(GameTestCase caseSpec, double value, std::chrono::sys_seconds measuredAt);

    // Возвращает спецификацию теста, по которой оценён замер.
    const GameTestCase& caseSpec() const noexcept;
    // Возвращает измеренное значение метрики.
    double value() const noexcept;
    // Возвращает величину отклонения от допустимой границы.
    double deviation() const noexcept;
    // Показывает, удовлетворяет ли измеренное значение условиям теста.
    bool passed() const noexcept;
    // Возвращает время измерения.
    std::chrono::sys_seconds measuredAt() const noexcept;

    // Сравнивает замеры одного теста и сообщает разницу значений и изменение результата проверки.
    BaselineDifference compareBaseline(const TestResult& baseline) const;
    // Возвращает отклонение от границы и его долю от границы, если она ненулевая.
    NormalizedDeviation normalizeDeviation() const;

private:
    GameTestCase caseSpec_;
    double value_;
    double deviation_;
    bool passed_;
    std::chrono::sys_seconds measuredAt_;
};

} // namespace gamedev
