#include "BugReport.h"

#include "DevTask.h"
#include "GameBuild.h"
#include "TestRun.h"
#include "exceptions.h"

#include <utility>

namespace gamedev {

BugReport::BugReport(std::string id, std::string title, BugSeverity severity, std::shared_ptr<const GameBuild> openedOnBuild,
                     GameTestCase regressionCase)
    : id_(std::move(id)),
      title_(std::move(title)),
      severity_(severity),
      openedOnBuild_(std::move(openedOnBuild)),
      regressionCase_(std::move(regressionCase))
{
    if (id_.empty() || title_.empty() || !openedOnBuild_ || severity_ < BugSeverity::Minor || severity_ > BugSeverity::Blocker) {
        throw InvalidTestEvidenceError("A bug report requires an ID, title, severity and an affected build");
    }
}

const std::string& BugReport::id() const noexcept { return id_; }

const std::string& BugReport::title() const noexcept { return title_; }

BugSeverity BugReport::severity() const noexcept { return severity_; }

BugStatus BugReport::status() const noexcept { return status_; }

const GameBuild& BugReport::openedOnBuild() const noexcept { return *openedOnBuild_; }

const GameTestCase& BugReport::regressionCase() const noexcept { return regressionCase_; }

const std::shared_ptr<const DevTask>& BugReport::fixTask() const noexcept { return fixTask_; }

const std::shared_ptr<const GameBuild>& BugReport::verifiedBuild() const noexcept { return verifiedBuild_; }

void BugReport::attachFixTask(std::shared_ptr<const DevTask> task)
{
    if (!task || task->projectId() != openedOnBuild_->projectId()) {
        throw ProjectConflictError("The fix task must belong to the reported build's project");
    }
    if (status_ != BugStatus::Open || fixTask_) {
        throw TaskTransitionError("Only an open bug without a fix task can receive one");
    }
    fixTask_ = std::move(task);
    status_ = BugStatus::FixInProgress;
}

void BugReport::verifyFix(const TestRun& run)
{
    const auto& result = regressionResult(run);
    const auto completedOn = fixTask_ ? fixTask_->completedOn() : std::nullopt;
    if (!completedOn || fixTask_->status() != TaskStatus::Done ||
        std::chrono::floor<std::chrono::days>(run.build().builtAt()) < *completedOn || !result.passed() ||
        run.build().buildNumber() <= openedOnBuild_->buildNumber() ||
        (verifiedBuild_ && verifiedBuild_.get() != &run.build() && run.build().buildNumber() <= verifiedBuild_->buildNumber())) {
        throw InvalidTestEvidenceError("Confirmation needs a completed fix and a passing regression on an eligible newer build");
    }
    verifiedBuild_ = run.buildReference();
    status_ = BugStatus::Verified;
}

bool BugReport::reopenOnRegression(const TestRun& run)
{
    const auto& result = regressionResult(run);
    if (status_ != BugStatus::Verified || run.build().buildNumber() <= verifiedBuild_->buildNumber() || result.passed()) {
        return false;
    }
    openedOnBuild_ = run.buildReference();
    fixTask_.reset();
    verifiedBuild_.reset();
    status_ = BugStatus::Open;
    return true;
}

const TestResult& BugReport::regressionResult(const TestRun& run) const
{
    if (run.build().projectId() != openedOnBuild_->projectId()) {
        throw ProjectConflictError("The regression run belongs to a different project");
    }
    const auto result = run.results().find(regressionCase_.id());
    if (!run.finishedAt() || result == run.results().end() || result->second.caseSpec() != regressionCase_) {
        throw InvalidTestEvidenceError("A completed run of the recorded regression test is required");
    }
    return result->second;
}

} // namespace gamedev
