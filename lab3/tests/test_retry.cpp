#include "AssetCatalog.h"
#include "BuildPipeline.h"
#include "GameDesign.h"
#include "LevelZone.h"
#include "Scene.h"
#include "exceptions.h"

#include "TestSupport.h"
#include <chrono>
#include <exception>
#include <iostream>

namespace lab3test {
void failAllocationAfter(int successfulAllocations) noexcept;
}

using namespace gamedev;
using namespace std::chrono;

int main() try
{
    const auto now = sys_seconds{sys_days{2026y / November / 29}};
    GameDesign design("p");
    auto scene = std::make_shared<Scene>("s", "Scene", 0, 1, 1);
    GameLevel level("l", "Level", scene, "z", "z", true);
    level.registerZone(LevelZone("z", "Zone", 1, 1));
    design.registerLevel(std::move(level));
    design.setStartingLevel("l");
    design.setLevelOrder({"l"});
    AssetCatalog catalog("p", {}, AssetBudget(0, 0, 0));
    BuildPipeline pipeline("p", 0);
    const SourceRevision source("commit", {}, now);
    const PlatformTarget target("target", "x86", {}, {CompressionMode::None}, {OptimizationMode::Release}, 10000);
    const BuildProfile profile("profile", target, OptimizationMode::Release, {}, CompressionMode::None);
    const auto retryable = pipeline.queueBuild(source, profile, design, catalog, 1, now, 2);

    // Allow the failure-map node, then fail in the first allocation of artifact construction.
    lab3test::failAllocationAfter(1);
    CHECK(!pipeline.runNextBuild(now));
    CHECK(retryable->status() == BuildJobStatus::Failed &&
           retryable->failureReason() == BuildFailureReason::TemporaryResourceFailure && retryable->attemptCount() == 1);
    pipeline.rescheduleFailedJob(*retryable, now + seconds{10});
    CHECK(retryable->status() == BuildJobStatus::Queued && pipeline.failedJobCount() == 0);
    CHECK(!pipeline.runNextBuild(now + seconds{9}));
    CHECK(pipeline.runNextBuild(now + seconds{10}));
    CHECK(retryable->attemptCount() == 2 && retryable->status() == BuildJobStatus::Succeeded);

    const auto exhausted = pipeline.queueBuild(source, profile, design, catalog, 1, now, 1);
    lab3test::failAllocationAfter(1);
    CHECK(!pipeline.runNextBuild(now));
    CHECK(exhausted->attemptCount() == 1 && exhausted->failureReason() == BuildFailureReason::TemporaryResourceFailure);
    bool rejected = false;
    try {
        pipeline.rescheduleFailedJob(*exhausted, now);
    } catch (const BuildJobStateError&) {
        rejected = true;
    }
    CHECK(rejected && exhausted->status() == BuildJobStatus::Failed && pipeline.pendingJobCount() == 0);
    std::cout << "Retry timing, success after temporary failure and exhaustion passed\n";
}
catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
