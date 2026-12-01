#pragma once

#include "BugReport.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class TestRun;

class BugTracker {
public:
    BugTracker(std::string projectId, std::set<BugSeverity> blockingSeverities, std::map<BugSeverity, int> severityWeights);
    BugTracker(const BugTracker&) = delete;
    BugTracker& operator=(const BugTracker&) = delete;

    const std::string& projectId() const noexcept;
    std::size_t reportCount() const noexcept;

    std::shared_ptr<BugReport> fileFromFailure(const TestRun& run, const std::string& caseId, BugSeverity severity, std::string bugId);
    std::vector<std::shared_ptr<const BugReport>> findReleaseBlockers(const GameBuild& build) const;

private:
    int weight(BugSeverity severity) const noexcept;

    std::string projectId_;
    std::map<std::string, std::shared_ptr<BugReport>> reports_;
    std::set<BugSeverity> blockingSeverities_;
    std::map<BugSeverity, int> severityWeights_;
};

} // namespace gamedev
