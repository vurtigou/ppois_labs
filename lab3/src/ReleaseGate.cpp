#include "ReleaseGate.h"

#include "BugTracker.h"
#include "GameBuild.h"
#include "ReleaseCandidate.h"
#include "exceptions.h"

#include <cmath>
#include <map>
#include <string_view>
#include <tuple>
#include <utility>

namespace gamedev {
namespace {

struct Evidence {
    const TestRun* run;
    const TestResult* result;
};

using EvidenceByCase = std::map<std::string, Evidence>;

bool laterThan(const Evidence& left, const Evidence& right)
{
    const auto rank = [](const Evidence& item) {
        return std::tuple{item.result->measuredAt(), std::string_view(item.run->id()),
                          std::string_view(item.result->caseSpec().id())};
    };
    return rank(left) > rank(right);
}

EvidenceByCase latestEvidence(const std::vector<TestRun>& runs)
{
    EvidenceByCase latest;
    const GameBuild* build = nullptr;
    for (const auto& run : runs) {
        if (!run.finishedAt()) {
            continue;
        }
        if (build && &run.build() != build) {
            throw InvalidTestEvidenceError("Coverage cannot combine evidence from different builds");
        }
        build = &run.build();
        for (const auto& [id, result] : run.results()) {
            const Evidence measurement{&run, &result};
            const auto [position, inserted] = latest.try_emplace(id, measurement);
            if (!inserted && laterThan(measurement, position->second)) {
                position->second = measurement;
            }
        }
    }
    return latest;
}

ReleaseGate::Coverage calculateCoverage(const EvidenceByCase& latest, const std::set<std::string>& requiredCaseIds)
{
    ReleaseGate::Coverage coverage;
    for (const auto& id : requiredCaseIds) {
        const auto result = latest.find(id);
        if (result == latest.end()) {
            coverage.missingCaseIds.insert(id);
        } else if (!result->second.result->passed()) {
            coverage.failedCaseIds.insert(id);
        }
    }
    std::size_t passed = 0;
    for (const auto& entry : latest) {
        passed += entry.second.result->passed() ? 1 : 0;
    }
    const auto total = latest.size() + coverage.missingCaseIds.size();
    if (total != 0) {
        coverage.passRatio = static_cast<double>(passed) / static_cast<double>(total);
    }
    return coverage;
}

BuildManifest::Metrics latestMetrics(const EvidenceByCase& latest)
{
    std::map<TestMetric, Evidence> byMetric;
    for (const auto& entry : latest) {
        const auto& measurement = entry.second;
        const auto metric = measurement.result->caseSpec().metric();
        const auto [position, inserted] = byMetric.try_emplace(metric, measurement);
        if (!inserted && laterThan(measurement, position->second)) {
            position->second = measurement;
        }
    }
    BuildManifest::Metrics metrics;
    for (const auto& [metric, measurement] : byMetric) {
        metrics.emplace(metric, measurement.result->value());
    }
    return metrics;
}

} // namespace

ReleaseGate::ReleaseGate(std::string id, std::set<std::string> requiredCaseIds, double minPassRatio,
                         bool requireNoBlockingBugs, bool requirePerformanceBudget)
    : id_(std::move(id)),
      requiredCaseIds_(std::move(requiredCaseIds)),
      minPassRatio_(minPassRatio),
      requireNoBlockingBugs_(requireNoBlockingBugs),
      requirePerformanceBudget_(requirePerformanceBudget)
{
    if (id_.empty() || requiredCaseIds_.contains("") || !std::isfinite(minPassRatio_) ||
        minPassRatio_ < 0.0 || minPassRatio_ > 1.0) {
        throw ReleaseBlockedError("A release gate requires an ID, valid required case IDs and a valid pass threshold");
    }
}

bool ReleaseGate::Assessment::passed() const noexcept
{
    return buildIntact && coverage.missingCaseIds.empty() && coverage.failedCaseIds.empty() &&
           meetsPassRatio && blockingBugIds.empty() && performanceEvidenceValid && performanceViolations.empty();
}

const std::string& ReleaseGate::id() const noexcept { return id_; }

ReleaseGate::Assessment ReleaseGate::assessGate(
    const ReleaseCandidate& candidate, const BugTracker& tracker, const PerformanceBudget& budget) const
{
    const auto& build = candidate.build();
    if (build.projectId() != tracker.projectId()) {
        throw ProjectConflictError("The release tracker belongs to a different project");
    }
    const auto latest = latestEvidence(candidate.runs());
    Assessment decision;
    decision.gateId = id_;
    decision.buildIntact = build.verifyBuildIntegrity();
    decision.coverage = calculateCoverage(latest, requiredCaseIds_);
    decision.meetsPassRatio = decision.coverage.passRatio >= minPassRatio_;
    if (requireNoBlockingBugs_) {
        for (const auto& report : tracker.findReleaseBlockers(build)) {
            decision.blockingBugIds.push_back(report->id());
        }
    }
    if (requirePerformanceBudget_) {
        try {
            decision.performanceViolations = budget.evaluatePerformance(build, latestMetrics(latest));
        } catch (const InvalidTestEvidenceError&) {
            decision.performanceEvidenceValid = false;
        }
    }
    return decision;
}

ReleaseGate::Coverage ReleaseGate::inspectTestCoverage(const std::vector<TestRun>& runs) const
{
    return calculateCoverage(latestEvidence(runs), requiredCaseIds_);
}

} // namespace gamedev
