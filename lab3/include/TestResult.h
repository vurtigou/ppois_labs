#pragma once

#include "GameTestCase.h"

#include <chrono>
#include <optional>

namespace gamedev {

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

    TestResult(GameTestCase caseSpec, double value, std::chrono::sys_seconds measuredAt);

    const GameTestCase& caseSpec() const noexcept;
    double value() const noexcept;
    double deviation() const noexcept;
    bool passed() const noexcept;
    std::chrono::sys_seconds measuredAt() const noexcept;

    BaselineDifference compareBaseline(const TestResult& baseline) const;
    NormalizedDeviation normalizeDeviation() const;

private:
    GameTestCase caseSpec_;
    double value_;
    double deviation_;
    bool passed_;
    std::chrono::sys_seconds measuredAt_;
};

} // namespace gamedev
