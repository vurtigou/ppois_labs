#pragma once

#include "BuildManifest.h"

#include <chrono>
#include <optional>
#include <string>

namespace gamedev {

class BuildPipeline;

enum class BuildJobStatus { Queued, Running, Succeeded, Failed, Cancelled };
enum class BuildFailureReason { Integrity, InvalidProfile, PlatformLimit, TemporaryResourceFailure, InternalError };

class BuildJob {
public:
    BuildJob(std::string id, BuildManifest manifest, std::chrono::sys_seconds queuedAt, int priority, int maxAttempts);

    const std::string& id() const noexcept;
    const BuildManifest& manifest() const noexcept;
    BuildJobStatus status() const noexcept;
    std::chrono::sys_seconds queuedAt() const noexcept;
    int priority() const noexcept;
    int attemptCount() const noexcept;
    int maxAttempts() const noexcept;
    std::chrono::sys_seconds nextAttemptAt() const noexcept;
    std::optional<BuildFailureReason> failureReason() const noexcept;

    bool isReady(std::chrono::sys_seconds now) const noexcept;
    void beginBuild(std::chrono::sys_seconds now);
    void finishBuildAttempt(std::optional<BuildFailureReason> outcome);

private:
    friend class BuildPipeline;

    void scheduleRetry(std::chrono::sys_seconds retryAt);
    void cancel();

    std::string id_;
    BuildManifest manifest_;
    BuildJobStatus status_{BuildJobStatus::Queued};
    std::chrono::sys_seconds queuedAt_;
    int priority_;
    int attemptCount_{};
    int maxAttempts_;
    std::chrono::sys_seconds nextAttemptAt_;
    std::optional<BuildFailureReason> failureReason_;
};

} // namespace gamedev
