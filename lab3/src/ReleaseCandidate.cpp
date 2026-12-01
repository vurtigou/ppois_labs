#include "ReleaseCandidate.h"

#include "GameBuild.h"
#include "exceptions.h"

#include <algorithm>
#include <set>
#include <utility>

namespace gamedev {
namespace {

void validateRepeatCases(const TestRun& earlier, const TestRun& later)
{
    for (const auto& [id, spec] : later.plannedCases()) {
        const auto before = earlier.plannedCases().find(id);
        if (before != earlier.plannedCases().end() && before->second != spec) {
            throw InvalidTestEvidenceError("Re-running a case on this build requires the same specification");
        }
    }
}

} // namespace

ReleaseCandidate::ReleaseCandidate(
    std::string id, std::string version, std::shared_ptr<const GameBuild> build, std::vector<ReleaseGate> gates)
    : id_(std::move(id)), version_(std::move(version)), build_(std::move(build)), gates_(std::move(gates))
{
    if (id_.empty() || version_.empty() || !build_ || gates_.empty()) {
        throw ReleaseBlockedError("A candidate requires an ID, a version, a build and release gates");
    }
    std::set<std::string> ids;
    for (const auto& gate : gates_) {
        if (!ids.insert(gate.id()).second) {
            throw ReleaseBlockedError("Candidate release gate IDs must be unique");
        }
    }
}

const std::string& ReleaseCandidate::id() const noexcept { return id_; }

const std::string& ReleaseCandidate::version() const noexcept { return version_; }

const GameBuild& ReleaseCandidate::build() const noexcept { return *build_; }

const std::vector<TestRun>& ReleaseCandidate::runs() const noexcept { return runs_; }

const std::vector<ReleaseGate>& ReleaseCandidate::gates() const noexcept { return gates_; }

CandidateStatus ReleaseCandidate::status() const noexcept { return status_; }

bool ReleaseCandidate::passedReleaseGates() const noexcept { return status_ == CandidateStatus::Approved; }

void ReleaseCandidate::attachEvidence(const TestRun& run)
{
    if (!run.finishedAt() || &run.build() != build_.get()) {
        throw InvalidTestEvidenceError("Candidate evidence requires a completed run of its own build");
    }
    for (const auto& existing : runs_) {
        if (existing.id() == run.id()) {
            throw InvalidTestEvidenceError("That evidence run is already attached to the candidate");
        }
        validateRepeatCases(existing, run);
    }
    runs_.push_back(run);
    status_ = CandidateStatus::Pending;
}

std::vector<ReleaseGate::Assessment> ReleaseCandidate::evaluateCandidate(
    const BugTracker& tracker, const PerformanceBudget& budget)
{
    std::vector<ReleaseGate::Assessment> decisions;
    decisions.reserve(gates_.size());
    for (const auto& gate : gates_) {
        decisions.push_back(gate.assessGate(*this, tracker, budget));
    }
    const auto passed = std::ranges::all_of(decisions, [](const auto& decision) { return decision.passed(); });
    status_ = passed ? CandidateStatus::Approved : CandidateStatus::Rejected;
    return decisions;
}

} // namespace gamedev
