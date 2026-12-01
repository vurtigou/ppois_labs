#pragma once

#include "TestResult.h"

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace gamedev {

class GameBuild;

class TestRun {
public:
    using Cases = std::map<std::string, GameTestCase>;
    using Results = std::map<std::string, TestResult>;

    TestRun(std::string id, std::shared_ptr<const GameBuild> build, Cases plannedCases, std::chrono::sys_seconds startedAt);

    const std::string& id() const noexcept;
    const GameBuild& build() const noexcept;
    std::shared_ptr<const GameBuild> buildReference() const noexcept;
    const Cases& plannedCases() const noexcept;
    const Results& results() const noexcept;
    std::chrono::sys_seconds startedAt() const noexcept;
    std::optional<std::chrono::sys_seconds> finishedAt() const noexcept;

    const TestResult& recordMeasurement(const std::string& caseId, double value, std::chrono::sys_seconds measuredAt);
    void finalizeTestRun(std::chrono::sys_seconds onDate);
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
