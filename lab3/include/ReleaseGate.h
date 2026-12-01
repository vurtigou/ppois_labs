#pragma once

#include "PerformanceBudget.h"
#include "TestRun.h"

#include <set>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class ReleaseCandidate;

class ReleaseGate {
public:
    struct Coverage {
        std::set<std::string> missingCaseIds;
        std::set<std::string> failedCaseIds;
        double passRatio{};
    };

    struct Assessment {
        std::string gateId;
        bool buildIntact{};
        Coverage coverage;
        bool meetsPassRatio{};
        std::vector<std::string> blockingBugIds;
        bool performanceEvidenceValid{true};
        std::vector<PerformanceBudget::Violation> performanceViolations;

        bool passed() const noexcept;
    };

    ReleaseGate(std::string id, std::set<std::string> requiredCaseIds, double minPassRatio,
                bool requireNoBlockingBugs, bool requirePerformanceBudget);

    const std::string& id() const noexcept;
    Assessment assessGate(const ReleaseCandidate& candidate, const BugTracker& tracker, const PerformanceBudget& budget) const;
    Coverage inspectTestCoverage(const std::vector<TestRun>& runs) const;

private:
    std::string id_;
    std::set<std::string> requiredCaseIds_;
    double minPassRatio_;
    bool requireNoBlockingBugs_;
    bool requirePerformanceBudget_;
};

} // namespace gamedev
