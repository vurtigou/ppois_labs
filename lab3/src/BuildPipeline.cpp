#include "BuildPipeline.h"

#include "AssetCatalog.h"
#include "GameDesign.h"
#include "exceptions.h"

#include <algorithm>
#include <atomic>
#include <limits>
#include <new>
#include <utility>

namespace gamedev {
namespace {

std::string nextJobId(const std::string& projectId)
{
    static std::atomic<std::uint64_t> sequence{1};
    return projectId + "-job-" + std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
}

bool precedes(const BuildJob& left, const BuildJob& right)
{
    if (left.priority() != right.priority()) {
        return left.priority() > right.priority();
    }
    return left.queuedAt() < right.queuedAt();
}

BuildFailureReason currentFailureReason() noexcept
{
    try {
        throw;
    } catch (const BuildIntegrityError&) {
        return BuildFailureReason::Integrity;
    } catch (const InvalidBuildProfileError&) {
        return BuildFailureReason::InvalidProfile;
    } catch (const CapacityExceededError&) {
        return BuildFailureReason::PlatformLimit;
    } catch (const std::bad_alloc&) {
        return BuildFailureReason::TemporaryResourceFailure;
    } catch (...) {
        return BuildFailureReason::InternalError;
    }
}

} // namespace

BuildPipeline::BuildPipeline(std::string projectId, std::uint64_t cacheMaxBytes)
    : projectId_(std::move(projectId)), cache_(cacheMaxBytes)
{
    if (projectId_.empty()) {
        throw ProjectConflictError("A build pipeline requires a project ID");
    }
}

const std::string& BuildPipeline::projectId() const noexcept { return projectId_; }

std::size_t BuildPipeline::pendingJobCount() const noexcept { return pendingJobs_.size(); }

std::size_t BuildPipeline::failedJobCount() const noexcept { return failedJobs_.size(); }

const std::map<std::string, std::shared_ptr<const GameBuild>>& BuildPipeline::builds() const noexcept { return builds_; }

const BuildCache& BuildPipeline::cache() const noexcept { return cache_; }

std::shared_ptr<const BuildJob> BuildPipeline::queueBuild(
    const SourceRevision& source, const BuildProfile& profile, const GameDesign& design, const AssetCatalog& catalog,
    int priority, std::chrono::sys_seconds now, int maxAttempts)
{
    if (projectId_ != design.projectId() || projectId_ != catalog.projectId()) {
        throw ProjectConflictError("The design and catalog must belong to the build pipeline's project");
    }
    if (maxAttempts <= 0) {
        throw BuildJobStateError("A build job requires a positive attempt limit");
    }
    auto snapshot = BuildManifest::capture(source, profile, design, catalog);
    auto job = std::make_shared<BuildJob>(nextJobId(projectId_), std::move(snapshot), now, priority, maxAttempts);
    pendingJobs_.push_back(job);
    return job;
}

std::shared_ptr<const GameBuild> BuildPipeline::runNextBuild(std::chrono::sys_seconds now)
{
    const auto selected = selectReadyJob(now);
    if (selected == pendingJobs_.end()) {
        return nullptr;
    }
    const auto job = *selected;
    const auto failureSlot = failedJobs_.try_emplace(job->id(), job).first;
    job->beginBuild(now);
    pendingJobs_.erase(selected);
    try {
        const auto build = buildArtifacts(*job, now);
        builds_.emplace(build->id(), build);
        job->finishBuildAttempt(std::nullopt);
        failedJobs_.erase(failureSlot);
        return build;
    } catch (...) {
        job->finishBuildAttempt(currentFailureReason());
        return nullptr;
    }
}

void BuildPipeline::rescheduleFailedJob(const BuildJob& job, std::chrono::sys_seconds retryAt)
{
    const auto found = failedJobs_.find(job.id());
    if (found == failedJobs_.end() || found->second.get() != &job) {
        throw BuildJobStateError("This job is not a failed job of the build pipeline");
    }
    pendingJobs_.reserve(pendingJobs_.size() + 1);
    found->second->scheduleRetry(retryAt);
    pendingJobs_.push_back(found->second);
    failedJobs_.erase(found);
}

void BuildPipeline::cancelQueuedBuild(const BuildJob& job)
{
    const auto found = std::ranges::find_if(pendingJobs_, [&](const auto& queued) { return queued.get() == &job; });
    if (found == pendingJobs_.end()) {
        throw BuildJobStateError("This job is not queued by the build pipeline");
    }
    (*found)->cancel();
    pendingJobs_.erase(found);
}

BuildPipeline::Queue::iterator BuildPipeline::selectReadyJob(std::chrono::sys_seconds now)
{
    auto selected = pendingJobs_.end();
    for (auto current = pendingJobs_.begin(); current != pendingJobs_.end(); ++current) {
        if ((*current)->isReady(now) && (selected == pendingJobs_.end() || precedes(**current, **selected))) {
            selected = current;
        }
    }
    return selected;
}

std::shared_ptr<const GameBuild> BuildPipeline::buildArtifacts(const BuildJob& job, std::chrono::sys_seconds now)
{
    if (builds_.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw BuildIntegrityError("Build numbers exceed the supported range");
    }
    const auto& manifest = job.manifest();
    auto bundle = cache_.reuseArtifacts(manifest, now);
    const bool cacheMiss = !bundle;
    if (cacheMiss) {
        BuildArtifact::Bundle generated;
        generated.emplace_back("game.gdp", manifest.makePackage(), manifest.calculateBuildKey());
        bundle = std::make_shared<const BuildArtifact::Bundle>(std::move(generated));
    }
    const auto number = static_cast<int>(builds_.size() + 1);
    auto build = std::make_shared<const GameBuild>(projectId_ + "-build-" + std::to_string(number),
                                                   projectId_, number, manifest, bundle, now);
    if (!build->verifyBuildIntegrity()) {
        throw BuildIntegrityError("The generated build failed integrity checks");
    }
    manifest.profile().target().checkInstallability(*build);
    if (cacheMiss) {
        cache_.cacheArtifacts(manifest, std::move(bundle), now);
    }
    return build;
}

} // namespace gamedev
