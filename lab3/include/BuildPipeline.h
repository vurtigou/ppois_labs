#pragma once

#include "BuildCache.h"
#include "BuildJob.h"
#include "GameBuild.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class AssetCatalog;
class GameDesign;

class BuildPipeline {
public:
    BuildPipeline(std::string projectId, std::uint64_t cacheMaxBytes);
    BuildPipeline(const BuildPipeline&) = delete;
    BuildPipeline& operator=(const BuildPipeline&) = delete;

    const std::string& projectId() const noexcept;
    std::size_t pendingJobCount() const noexcept;
    std::size_t failedJobCount() const noexcept;
    const std::map<std::string, std::shared_ptr<const GameBuild>>& builds() const noexcept;
    const BuildCache& cache() const noexcept;

    std::shared_ptr<const BuildJob> queueBuild(const SourceRevision& source, const BuildProfile& profile,
                                               const GameDesign& design, const AssetCatalog& catalog, int priority,
                                               std::chrono::sys_seconds now, int maxAttempts = 3);
    std::shared_ptr<const GameBuild> runNextBuild(std::chrono::sys_seconds now);
    void rescheduleFailedJob(const BuildJob& job, std::chrono::sys_seconds retryAt);
    void cancelQueuedBuild(const BuildJob& job);

private:
    using Queue = std::vector<std::shared_ptr<BuildJob>>;

    Queue::iterator selectReadyJob(std::chrono::sys_seconds now);
    std::shared_ptr<const GameBuild> buildArtifacts(const BuildJob& job, std::chrono::sys_seconds now);

    std::string projectId_;
    Queue pendingJobs_;
    std::map<std::string, std::shared_ptr<BuildJob>> failedJobs_;
    std::map<std::string, std::shared_ptr<const GameBuild>> builds_;
    BuildCache cache_;
};

} // namespace gamedev
