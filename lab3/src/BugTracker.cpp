#include "BugTracker.h"

#include "GameBuild.h"
#include "TestRun.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

BugTracker::BugTracker(std::string projectId, std::set<BugSeverity> blockingSeverities, std::map<BugSeverity, int> severityWeights)
    : projectId_(std::move(projectId)),
      blockingSeverities_(std::move(blockingSeverities)),
      severityWeights_(std::move(severityWeights))
{
    if (projectId_.empty()) {
        throw ProjectConflictError("A bug tracker requires a project ID");
    }
}

const std::string& BugTracker::projectId() const noexcept { return projectId_; }

std::size_t BugTracker::reportCount() const noexcept { return reports_.size(); }

std::shared_ptr<BugReport> BugTracker::fileFromFailure(
    const TestRun& run, const std::string& caseId, BugSeverity severity, std::string bugId)
{
    if (run.build().projectId() != projectId_) {
        throw ProjectConflictError("The failed test run belongs to a different project");
    }
    const auto result = run.results().find(caseId);
    if (bugId.empty() || !run.finishedAt() || result == run.results().end() || result->second.passed()) {
        throw InvalidTestEvidenceError("Filing a bug requires an ID and a failed result from a completed run");
    }
    const auto idOwner = reports_.find(bugId);
    if (idOwner != reports_.end() && idOwner->second->regressionCase().id() != caseId) {
        throw ProjectConflictError("The bug ID is already assigned to a different test case");
    }
    const auto duplicate = std::ranges::find_if(reports_, [&](const auto& entry) {
        return entry.second->regressionCase().id() == caseId;
    });
    const auto& spec = result->second.caseSpec();
    if (duplicate != reports_.end()) {
        const auto& report = duplicate->second;
        if (report->regressionCase() != spec) {
            throw InvalidTestEvidenceError("A duplicate bug must reference the same regression test specification");
        }
        report->reopenOnRegression(run);
        return report;
    }
    auto report = std::make_shared<BugReport>(bugId, spec.title(), severity, run.buildReference(), spec);
    reports_.emplace(std::move(bugId), report);
    return report;
}

std::vector<std::shared_ptr<const BugReport>> BugTracker::findReleaseBlockers(const GameBuild& build) const
{
    if (build.projectId() != projectId_) {
        throw ProjectConflictError("The requested build belongs to a different project");
    }
    std::vector<std::shared_ptr<const BugReport>> blockers;
    for (const auto& entry : reports_) {
        const auto& report = entry.second;
        if (blockingSeverities_.contains(report->severity()) &&
            report->openedOnBuild().buildNumber() <= build.buildNumber() && report->verifiedBuild().get() != &build) {
            blockers.push_back(report);
        }
    }
    std::ranges::sort(blockers, [this](const auto& left, const auto& right) {
        const auto leftWeight = weight(left->severity());
        const auto rightWeight = weight(right->severity());
        if (leftWeight != rightWeight) {
            return leftWeight > rightWeight;
        }
        if (left->severity() != right->severity()) {
            return left->severity() > right->severity();
        }
        return left->id() < right->id();
    });
    return blockers;
}

int BugTracker::weight(BugSeverity severity) const noexcept
{
    const auto found = severityWeights_.find(severity);
    return found == severityWeights_.end() ? static_cast<int>(severity) : found->second;
}

} // namespace gamedev
