#include "TestRun.h"

#include "GameBuild.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

TestRun::TestRun(std::string id, std::shared_ptr<const GameBuild> build, Cases plannedCases, std::chrono::sys_seconds startedAt)
    : id_(std::move(id)), build_(std::move(build)), plannedCases_(std::move(plannedCases)), startedAt_(startedAt)
{
    if (id_.empty() || !build_ || plannedCases_.empty() || startedAt_ < build_->builtAt()) {
        throw InvalidTestEvidenceError("A test run requires an ID, a build, test cases and a valid start time");
    }
    for (const auto& [id, spec] : plannedCases_) {
        if (id != spec.id()) {
            throw InvalidTestEvidenceError("A planned case ID does not match its test specification");
        }
    }
}

const std::string& TestRun::id() const noexcept { return id_; }

const GameBuild& TestRun::build() const noexcept { return *build_; }

std::shared_ptr<const GameBuild> TestRun::buildReference() const noexcept { return build_; }

const TestRun::Cases& TestRun::plannedCases() const noexcept { return plannedCases_; }

const TestRun::Results& TestRun::results() const noexcept { return results_; }

std::chrono::sys_seconds TestRun::startedAt() const noexcept { return startedAt_; }

std::optional<std::chrono::sys_seconds> TestRun::finishedAt() const noexcept { return finishedAt_; }

const TestResult& TestRun::recordMeasurement(const std::string& caseId, double value, std::chrono::sys_seconds measuredAt)
{
    const auto spec = plannedCases_.find(caseId);
    if (finishedAt_ || measuredAt < startedAt_ || spec == plannedCases_.end() || results_.contains(caseId)) {
        throw InvalidTestEvidenceError("Recording requires a planned, unmeasured case in an active run");
    }
    return results_.try_emplace(caseId, spec->second, value, measuredAt).first->second;
}

void TestRun::finalizeTestRun(std::chrono::sys_seconds onDate)
{
    const auto afterEnd = [onDate](const auto& entry) { return entry.second.measuredAt() > onDate; };
    if (finishedAt_ || onDate < startedAt_ || results_.size() != plannedCases_.size() ||
        std::ranges::any_of(results_, afterEnd)) {
        throw InvalidTestEvidenceError("Finalizing requires all planned measurements and a valid finish time");
    }
    finishedAt_ = onDate;
}

double TestRun::calculatePassRatio() const
{
    const auto passed = std::ranges::count_if(results_, [](const auto& entry) { return entry.second.passed(); });
    return static_cast<double>(passed) / static_cast<double>(plannedCases_.size());
}

} // namespace gamedev
