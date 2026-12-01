#pragma once

#include "PerformanceBudget.h"
#include "TestRun.h"

#include <chrono>
#include <memory>
#include <set>
#include <string>

namespace gamedev {

class TestSuite {
public:
    TestSuite(std::string id, std::string name, std::set<std::string> requiredTags, PerformanceBudget budget);

    const std::string& id() const noexcept;
    const PerformanceBudget& budget() const noexcept;
    const TestRun::Cases& cases() const noexcept;
    void registerCase(GameTestCase testCase);

    std::set<std::string> selectTestsForChanges(const BuildManifest& currentManifest, const BuildManifest& previousManifest) const;
    TestRun planTestRun(std::shared_ptr<const GameBuild> build, const std::set<std::string>& caseIds,
                        std::string runId, std::chrono::sys_seconds now) const;

private:
    std::string id_;
    std::string name_;
    TestRun::Cases cases_;
    std::set<std::string> requiredTags_;
    PerformanceBudget budget_;
};

} // namespace gamedev
