#include "AssetCatalog.h"
#include "BuildPipeline.h"
#include "Encounter.h"
#include "EnemyArchetype.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "PerformanceBudget.h"
#include "Prefab.h"
#include "Scene.h"
#include "exceptions.h"

#include "TestSupport.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <utility>

using namespace gamedev;
using namespace std::chrono;

using lab3test::expectError;

namespace {

PlatformTarget target(std::uint64_t maxBytes = 100000, std::string architecture = "x86_64")
{
    return PlatformTarget("desktop", std::move(architecture), {"shadows", "sound"},
                          {CompressionMode::None, CompressionMode::RunLength}, {OptimizationMode::Release}, maxBytes);
}

} // namespace

void testBuild()
{
    const auto now = sys_seconds{sys_days{2026y / November / 29}};
    const SourceRevision base("c0", {{"src\\main.cpp", "a"}, {"old.cpp", "x"}}, now);
    const SourceRevision source("c1", {{"src/./main.cpp", "b"}, {"new.cpp", "y"}}, now);
    const SourceRevision equivalent("c1", {{"./src//main.cpp", "b"}, {"dir/../new.cpp", "y"}}, now);
    CHECK(source.verifySourceHash() && source.contentHash() == equivalent.contentHash());
    const auto files = source.diffSourceFiles(base);
    CHECK((files.modified == std::set<std::string>{"src/main.cpp"}));
    CHECK((files.added == std::set<std::string>{"new.cpp"}));
    CHECK((files.removed == std::set<std::string>{"old.cpp"}));
    expectError<BuildIntegrityError>([&] { SourceRevision("bad", {{"../outside", "a"}}, now); });
    expectError<BuildIntegrityError>([&] { SourceRevision("bad", {{"file", "a"}, {"./file", "b"}}, now); });

    const auto platform = target();
    const BuildProfile profile("release", platform, OptimizationMode::Release, {"sound"}, CompressionMode::None);
    CHECK((platform.suggestFeatures({"sound", "unsupported"}) == std::set<std::string>{"sound"}));
    profile.validateForTarget();
    const BuildProfile invalid("bad", platform, OptimizationMode::Debug, {"sound"}, CompressionMode::None);
    expectError<InvalidBuildProfileError>([&] { invalid.validateForTarget(); });
    const BuildProfile alternateTarget("release", target(100000, "aarch64"), OptimizationMode::Release, {"sound"},
                                       CompressionMode::None);
    CHECK(profile.makeProfileFingerprint() != alternateTarget.makeProfileFingerprint());

    GameStudio studio("studio", "Studio");
    GameProject::Limits limits;
    limits.allowedAssetFormats = {"raw"};
    limits.maxTotalAssetBytes = 1000;
    limits.buildCacheBytes = 200000;
    auto& project = studio.openProject("p", "Project", limits);
    auto& pipeline = project.pipeline();
    auto& catalog = project.assetCatalog();
    auto& design = project.design();
    const auto asset = std::make_shared<GameAsset>("main", "Main resource", "raw");
    const auto dependency = std::make_shared<GameAsset>("dep", "Dependency", "raw");
    catalog.registerAsset(asset, AssetRevision("main", 1, now, AssetRevision::Bytes(20, 3)));
    catalog.registerAsset(dependency, AssetRevision("dep", 1, now, AssetRevision::Bytes(5, 9)));
    catalog.linkAssets(*asset, *dependency, 1);
    auto scene = std::make_shared<Scene>("scene", "Scene", 2, 10, 10);
    const auto prefab = std::make_shared<Prefab>("template", "Template", 2, 1, GameAsset::References{asset});
    auto& sprite = scene->placeObject(prefab->instantiate("sprite", 1, 1, 1));
    GameLevel level("level", "Level", scene, "start", "end", true);
    const auto start = level.registerZone(LevelZone("start", "Start", 10, 10));
    const auto end = level.registerZone(LevelZone("end", "End", 10, 10));
    level.connectZones(*start, *end, 6);
    const auto guard = std::make_shared<EnemyArchetype>("guard", "Guard", EnemyKind::Melee, 12, 3, 0.1);
    start->placeSpawnPoint(SpawnPoint("spawn", 1, 1, EnemyKind::Melee, 2, 1));
    start->registerEncounter(std::make_shared<Encounter>("fight", Encounter::EnemyCounts{{guard, 2}}, 20, 10, true, true));
    design.registerLevel(std::move(level));
    Quest quest("investigate", "Investigate", RewardTable("loot", {{"token", 1}}, {{"token", 2}}, {"token"}), true);
    quest.registerObjective(QuestObjective("clear", EventType::DefeatEnemy, start, 2));
    quest.registerObjective(QuestObjective("exit", EventType::EnterZone, end, 1, {"clear"}));
    design.registerQuest(std::move(quest));
    design.setStartingLevel("level");
    design.setLevelOrder({"level"});

    const auto invalidSource = SourceRevision("c2", "invalid", {{"main.cpp","y"}}, now);
    expectError<BuildIntegrityError>([&] { pipeline.queueBuild(invalidSource, profile, design, catalog, 1, now); });
    expectError<InvalidBuildProfileError>([&] { pipeline.queueBuild(source, invalid, design, catalog, 1, now); });
    CHECK(pipeline.pendingJobCount() == 0);
    const auto low = pipeline.queueBuild(source, profile, design, catalog, 1, now);
    const auto high = pipeline.queueBuild(equivalent, profile, design, catalog, 7, now + seconds{1});
    const auto toCancel = pipeline.queueBuild(source, profile, design, catalog, 10, now);
    pipeline.cancelQueuedBuild(*toCancel);
    CHECK(toCancel->status() == BuildJobStatus::Cancelled && pipeline.pendingJobCount() == 2);
    expectError<BuildJobStateError>([&] { pipeline.cancelQueuedBuild(*toCancel); });
    CHECK(!pipeline.runNextBuild(now - seconds{1}));

    const auto frozenHash = high->manifest().designHash();
    const auto frozenPackage = high->manifest().makePackage();
    sprite.moveWithinScene(*scene, 4, 4);
    asset->registerRevision(AssetRevision("main", 2, now + seconds{2}, AssetRevision::Bytes(23, 4)));
    asset->approveRevision(2, catalog);
    const auto first = pipeline.runNextBuild(now + seconds{2});
    CHECK(first && high->status() == BuildJobStatus::Succeeded && low->status() == BuildJobStatus::Queued);
    CHECK(first->buildNumber() == 1 && first->manifest().designHash() == frozenHash);
    CHECK(first->manifest().assetVersions().at("main")->version() == 1);
    CHECK(first->manifest().assetVersions().at("dep")->version() == 1);
    CHECK(first->manifest().metrics().at(BuildMetric::AssetBytes) == 25);
    CHECK(first->manifest().source().commitId() == source.commitId());
    CHECK(first->manifest().designVersion() == design.version());
    const auto& snapshot = first->manifest().designSnapshot();
    const std::string representation(snapshot.begin(), snapshot.end());
    for (const std::string_view token : {"5:Guard", "4:loot", "4:exit", "5:token"}) {
        CHECK(representation.find(token) != std::string::npos);
    }
    CHECK(first->artifacts().front().blob() == frozenPackage && first->verifyBuildIntegrity());
    const auto reused = pipeline.runNextBuild(now + seconds{3});
    CHECK(reused && reused->buildNumber() == 2 && &first->artifacts() == &reused->artifacts());
    CHECK(pipeline.cache().entryCount() == 1);

    const auto changed = pipeline.queueBuild(source, profile, design, catalog, 1, now + seconds{3});
    const auto diff = changed->manifest().diffManifest(first->manifest());
    CHECK(diff.designChanged && !diff.profileChanged && !diff.sourceRevisionChanged);
    CHECK((diff.modifiedAssets == std::set<std::string>{"main"}));
    CHECK(diff.changedMetrics.contains(BuildMetric::AssetBytes));
    const auto rebuilt = pipeline.runNextBuild(now + seconds{3});
    CHECK(rebuilt && rebuilt->buildNumber() == 3 && rebuilt->manifest().designHash() != frozenHash);
    CHECK(rebuilt->manifest().assetVersions().at("main")->version() == 2 && rebuilt->verifyBuildIntegrity());

    const BuildManifest withoutAssets("p", source, profile, design.version(), rebuilt->manifest().designSnapshot(), {}, {});
    const auto reduced = withoutAssets.diffManifest(rebuilt->manifest());
    CHECK((reduced.removedAssets == std::set<std::string>{"dep", "main"}));
    CHECK(reduced.changedMetrics.contains(BuildMetric::AssetBytes));
    CHECK(rebuilt->manifest().diffManifest(withoutAssets).addedAssets == reduced.removedAssets);
    expectError<ProjectConflictError>([&] {
        const BuildManifest foreign("foreign", source, profile, 1, {1}, {}, {});
        rebuilt->manifest().diffManifest(foreign);
    });

    const auto tightTarget = target(1);
    const BuildProfile tight("tight", tightTarget, OptimizationMode::Release, {}, CompressionMode::None);
    const auto failing = pipeline.queueBuild(source, tight, design, catalog, 1, now);
    CHECK(!pipeline.runNextBuild(now));
    CHECK(failing->status() == BuildJobStatus::Failed && failing->failureReason() == BuildFailureReason::PlatformLimit);
    CHECK(failing->attemptCount() == 1 && pipeline.failedJobCount() == 1 && pipeline.builds().size() == 3);
    expectError<BuildJobStateError>([&] { pipeline.rescheduleFailedJob(*failing, now + seconds{1}); });
    expectError<InvalidBuildProfileError>([&] { target(100000, "arm").checkInstallability(*first); });

    BuildJob direct("direct", first->manifest(), now, 1, 1);
    expectError<BuildJobStateError>([&] { direct.finishBuildAttempt(std::nullopt); });
    expectError<BuildJobStateError>([&] { direct.beginBuild(now - seconds{1}); });
    direct.beginBuild(now);
    direct.finishBuildAttempt(BuildFailureReason::TemporaryResourceFailure);
    CHECK(direct.status() == BuildJobStatus::Failed && direct.attemptCount() == 1);

    const auto parts = first->artifacts().front().splitArtifact(31);
    BuildArtifact::Bytes joined;
    for (const auto& part : parts) {
        CHECK(part.byteSize() <= 31 && part.verifyArtifact() && part.manifestKey() == first->manifest().calculateBuildKey());
        joined.insert(joined.end(), part.blob().begin(), part.blob().end());
    }
    CHECK(joined == first->artifacts().front().blob());
    expectError<BuildIntegrityError>([&] { first->artifacts().front().splitArtifact(0); });
    const auto sizes = rebuilt->compareBuildSize(*first);
    CHECK(sizes.corresponding.contains("game.gdp") && sizes.added.empty() && sizes.removed.empty());

    const BuildProfile compressed("packed", platform, OptimizationMode::Release, {}, CompressionMode::RunLength);
    const auto packed = pipeline.queueBuild(source, compressed, design, catalog, 1, now);
    const auto compressedBuild = pipeline.runNextBuild(now);
    CHECK(compressedBuild && compressedBuild->verifyBuildIntegrity() && packed->status() == BuildJobStatus::Succeeded);
    CHECK(compressedBuild->artifacts().front().blob() != rebuilt->artifacts().front().blob());

    BuildCache lru(10);
    const auto manifestA = first->manifest();
    const auto manifestB = rebuilt->manifest();
    const auto manifestC = compressedBuild->manifest();
    const auto small = [](const BuildManifest& manifest, const char* name) {
        return std::make_shared<BuildArtifact::Bundle>(BuildArtifact::Bundle{
            BuildArtifact(name, BuildArtifact::Bytes(5, 7), manifest.calculateBuildKey())});
    };
    const auto bundleA = small(manifestA, "a");
    const auto bundleB = small(manifestB, "b");
    const auto bundleC = small(manifestC, "c");
    lru.cacheArtifacts(manifestA, bundleA, now);
    lru.cacheArtifacts(manifestB, bundleB, now + seconds{1});
    CHECK(lru.reuseArtifacts(manifestA, now + seconds{2}) == bundleA);
    lru.cacheArtifacts(manifestC, bundleC, now + seconds{3});
    CHECK(lru.entryCount() == 2 && !lru.reuseArtifacts(manifestB, now + seconds{4}));
    CHECK(lru.reuseArtifacts(manifestC, now + seconds{4}) == bundleC);
    (*bundleA)[0] = BuildArtifact("a", {7}, "bad", manifestA.calculateBuildKey(), 1);
    CHECK(!lru.reuseArtifacts(manifestA, now + seconds{4}) && lru.entryCount() == 1);
    expectError<BuildIntegrityError>([&] { lru.cacheArtifacts(manifestA, bundleA, now); });

    const PerformanceBudget budget(platform, 60.0, 100, 2000, 10);
    const BuildManifest::Metrics samples{{BuildMetric::FramesPerSecond, 48}, {BuildMetric::LoadTimeMs, 150},
                                        {BuildMetric::MemoryBytes, 1999}, {BuildMetric::DrawCalls, 20}};
    const auto ranked = budget.rankBottlenecks(*first, samples);
    CHECK(ranked.size() == 3);
    CHECK(ranked.front().violation.metric == BuildMetric::DrawCalls && ranked.front().relativeExcess == 1.0);
    CHECK(ranked[1].violation.metric == BuildMetric::LoadTimeMs && ranked[1].relativeExcess == 0.5);
    CHECK(ranked[2].violation.metric == BuildMetric::FramesPerSecond && std::abs(ranked[2].relativeExcess - 0.2) < 1e-9);
    expectError<InvalidTestEvidenceError>([&] { budget.evaluatePerformance(*first, {}); });
    const PerformanceBudget wrongPlatform(target(100000, "arm"), 60, 100, 2000, 10);
    expectError<InvalidTestEvidenceError>([&] { wrongPlatform.evaluatePerformance(*first, samples); });
    std::cout << "Build pipeline, real assets and scenes integration passed\n";
}
