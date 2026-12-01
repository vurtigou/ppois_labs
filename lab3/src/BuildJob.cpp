#include "BuildJob.h"

#include "exceptions.h"

#include <utility>

namespace gamedev {

BuildJob::BuildJob(std::string id, BuildManifest manifest, std::chrono::sys_seconds queuedAt, int priority, int maxAttempts)
    : id_(std::move(id)),
      manifest_(std::move(manifest)),
      queuedAt_(queuedAt),
      priority_(priority),
      maxAttempts_(maxAttempts),
      nextAttemptAt_(queuedAt)
{
    if (id_.empty() || maxAttempts_ <= 0) {
        throw BuildJobStateError("A build job requires an ID and a positive attempt limit");
    }
}

const std::string& BuildJob::id() const noexcept { return id_; }

const BuildManifest& BuildJob::manifest() const noexcept { return manifest_; }

BuildJobStatus BuildJob::status() const noexcept { return status_; }

std::chrono::sys_seconds BuildJob::queuedAt() const noexcept { return queuedAt_; }

int BuildJob::priority() const noexcept { return priority_; }

int BuildJob::attemptCount() const noexcept { return attemptCount_; }

int BuildJob::maxAttempts() const noexcept { return maxAttempts_; }

std::chrono::sys_seconds BuildJob::nextAttemptAt() const noexcept { return nextAttemptAt_; }

std::optional<BuildFailureReason> BuildJob::failureReason() const noexcept { return failureReason_; }

bool BuildJob::isReady(std::chrono::sys_seconds now) const noexcept
{
    return status_ == BuildJobStatus::Queued && attemptCount_ < maxAttempts_ && now >= nextAttemptAt_;
}

void BuildJob::beginBuild(std::chrono::sys_seconds now)
{
    if (!isReady(now)) {
        throw BuildJobStateError("The job is not ready to begin an attempt");
    }
    ++attemptCount_;
    nextAttemptAt_ = now;
    failureReason_.reset();
    status_ = BuildJobStatus::Running;
}

void BuildJob::finishBuildAttempt(std::optional<BuildFailureReason> outcome)
{
    if (status_ != BuildJobStatus::Running) {
        throw BuildJobStateError("Only a running build attempt can be finished");
    }
    failureReason_ = outcome;
    status_ = outcome ? BuildJobStatus::Failed : BuildJobStatus::Succeeded;
}

void BuildJob::scheduleRetry(std::chrono::sys_seconds retryAt)
{
    if (status_ != BuildJobStatus::Failed || failureReason_ != BuildFailureReason::TemporaryResourceFailure ||
        attemptCount_ >= maxAttempts_ || retryAt < nextAttemptAt_) {
        throw BuildJobStateError("Only a retryable failed job with attempts remaining can be scheduled again");
    }
    nextAttemptAt_ = retryAt;
    failureReason_.reset();
    status_ = BuildJobStatus::Queued;
}

void BuildJob::cancel()
{
    if (status_ != BuildJobStatus::Queued) {
        throw BuildJobStateError("Only queued build jobs can be cancelled");
    }
    status_ = BuildJobStatus::Cancelled;
}

} // namespace gamedev
