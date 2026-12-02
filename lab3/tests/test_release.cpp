#include "AssetCatalog.h"
#include "Backlog.h"
#include "BugTracker.h"
#include "BuildPipeline.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "Milestone.h"
#include "ReleaseCandidate.h"
#include "ReleaseChannel.h"
#include "Scene.h"
#include "TestSuite.h"
#include "exceptions.h"

#include "TestSupport.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <utility>

using namespace gamedev;
using namespace std::chrono;

using lab3test::expectError;

namespace {

void attachDesign(GameProject& project)
{
    auto scene = std::make_shared<Scene>("scene", "Scene", 1, 10, 10);
    GameLevel level("level", "Level", scene, "start", "end", true);
    const auto from = level.registerZone(LevelZone("start", "Start", 10, 10));
    const auto to = level.registerZone(LevelZone("end", "End", 10, 10));
    level.connectZones(*from, *to, 3.0);
    project.design().registerLevel(std::move(level));
    project.design().setStartingLevel("level");
    project.design().setLevelOrder({"level"});
}

auto build(GameProject& project, const BuildProfile& profile, std::string commit, const std::string& hash, sys_seconds now)
{
    const SourceRevision source(std::move(commit), {{"render/draw.cpp", hash}}, now);
    const auto queued = project.pipeline().queueBuild(source, profile, project.design(), project.assetCatalog(), 1, now);
    auto result = project.pipeline().runNextBuild(now);
    CHECK(result && queued->status() == BuildJobStatus::Succeeded && result->verifyBuildIntegrity());
    return result;
}

const std::set<std::string> allCases{"fps", "load", "memory", "draw"};

TestRun measure(const TestSuite& suite, const std::shared_ptr<const GameBuild>& build, std::string id, sys_seconds date,
                double fps, double load = 90)
{
    auto run = suite.planTestRun(build, allCases, std::move(id), date);
    run.recordMeasurement("fps", fps, date);
    run.recordMeasurement("load", load, date);
    run.recordMeasurement("memory", 1000, date);
    run.recordMeasurement("draw", 20, date);
    run.finalizeTestRun(date);
    return run;
}

void completeRollout(ReleaseChannel& channel)
{
    for (int iteration = 0; iteration < 100 && channel.rollout()->status() == RolloutStatus::Active; ++iteration) {
        channel.applyRolloutObservations(0, 400);
    }
    CHECK(channel.rollout()->status() == RolloutStatus::Completed);
}

} // namespace

void testRelease()
{
    const auto day = sys_days{2026y / November / 30};
    const auto now = sys_seconds{day};
    const PlatformTarget platform("desktop", "x86_64", {}, {CompressionMode::None}, {OptimizationMode::Release}, 100000);
    const BuildProfile profile("release", platform, OptimizationMode::Release, {}, CompressionMode::None);
    const PerformanceBudget budget(platform, 60, 100, 2000, 20);
    const GameTestCase fps("fps", "Frame rate", {"mandatory"}, TestMetric::FramesPerSecond, MetricComparator::AtLeast, 60, {});
    const GameTestCase load("load", "Loading time", {}, TestMetric::LoadTimeMs, MetricComparator::AtMost, {}, 100, {"render"});
    const GameTestCase memory("memory", "Memory", {}, TestMetric::MemoryBytes, MetricComparator::Between, 0, 2000, {}, {"texture"});
    const GameTestCase draw("draw", "Draw calls", {"design"}, TestMetric::DrawCalls, MetricComparator::AtMost, {}, 20);
    const GameTestCase feature("feature", "Profile", {"profile"}, TestMetric::LevelCount, MetricComparator::AtLeast, 1, {});
    TestSuite suite("tests", "Test suite", {"mandatory"}, budget);
    for (const auto& spec : {fps, load, memory, draw, feature}) {
        suite.registerCase(spec);
    }
    CHECK(suite.id() == "tests" && suite.budget().minFps() == 60 && suite.cases().at("fps") == fps);
    expectError<InvalidTestEvidenceError>([&] { suite.registerCase(fps); });
    expectError<InvalidTestEvidenceError>([&] { TestSuite("", "Invalid suite", {}, budget); });
    expectError<InvalidTestEvidenceError>([&] {
        GameTestCase("inverted", "Inverted range", {}, TestMetric::MemoryBytes, MetricComparator::Between, 10, 5);
    });
    const TestResult fast(fps, 70, now);
    expectError<InvalidTestEvidenceError>([&] { fast.compareBaseline(TestResult(load, 90, now)); });
    const GameTestCase zero("zero", "Zero", {}, TestMetric::DrawCalls, MetricComparator::AtMost, {}, 0);
    CHECK(!TestResult(zero, 1, now).normalizeDeviation().relative);
    CHECK(fps.judgeMeasurement(60).passed && fps.judgeMeasurement(54).deviation == 6);
    CHECK(memory.judgeMeasurement(2000).passed && memory.judgeMeasurement(2001).deviation == 1);
    expectError<InvalidTestEvidenceError>([&] { fps.judgeMeasurement(std::numeric_limits<double>::quiet_NaN()); });

    GameStudio studio("studio", "Studio");
    GameProject::Limits limits;
    limits.buildCacheBytes = 10000;
    limits.blockingSeverities = {BugSeverity::Critical, BugSeverity::Blocker};
    limits.severityWeights = {{BugSeverity::Critical, 7}, {BugSeverity::Blocker, 15}};
    auto& project = studio.openProject("project", "Project", limits);
    auto& other = studio.openProject("other", "Other", limits);
    auto& member = studio.registerMember("member", "Member", {Skill::Programming}, 40);
    studio.allocateMember(project, member, 40);
    attachDesign(project);
    attachDesign(other);
    auto& tracker = project.bugTracker();

    const auto stableBuild = build(project, profile, "stable", "hash0", now);
    const auto badBuild = build(project, profile, "bug", "hash1", now + seconds{1});
    CHECK((suite.selectTestsForChanges(badBuild->manifest(), stableBuild->manifest()) == std::set<std::string>{"fps", "load"}));
    CHECK((suite.selectTestsForChanges(stableBuild->manifest(), stableBuild->manifest()) == std::set<std::string>{"fps"}));
    const auto foreignBuild = build(other, profile, "foreign", "hash2", now + seconds{2});
    expectError<InvalidTestEvidenceError>([&] {
        suite.planTestRun(badBuild, {}, "empty", now + seconds{1});
    });

    expectError<InvalidTestEvidenceError>([&] { suite.planTestRun(badBuild, {"unknown"}, "unknown", now + seconds{1}); });
    expectError<InvalidTestEvidenceError>([&] { suite.planTestRun(badBuild, {"fps"}, "early", now); });
    auto dated = suite.planTestRun(badBuild, {"fps"}, "dated", now + seconds{1});
    dated.recordMeasurement("fps", 60, now + seconds{3});
    expectError<InvalidTestEvidenceError>([&] { dated.finalizeTestRun(now + seconds{2}); });
    dated.finalizeTestRun(now + seconds{3});

    const ReleaseGate gate("production", allCases, 1.0, true, true);
    expectError<ReleaseBlockedError>([&] { ReleaseCandidate("empty", "1", stableBuild, {}); });
    expectError<ReleaseBlockedError>([&] { ReleaseCandidate("duplicate", "1", stableBuild, {gate, gate}); });
    ReleaseCandidate stable("stable", "1.9.0", stableBuild, {gate});
    stable.attachEvidence(measure(suite, stableBuild, "stable-run", now + seconds{1}, 60));
    CHECK(stable.evaluateCandidate(tracker, budget).front().passed() && stable.passedReleaseGates());

    ReleaseChannel channel("production", project.id(), "Production", 10, 15, 0.02, 100);
    channel.publishCandidate(stable, tracker, budget, 10);
    expectError<ReleaseBlockedError>([&] { channel.rollbackChannel(); });
    completeRollout(channel);
    CHECK(channel.stableCandidate()->version() == "1.9.0" && channel.history().empty());
    CHECK(channel.id() == "production" && channel.projectId() == project.id() && channel.name() == "Production");
    expectError<ReleaseBlockedError>([&] { channel.rollbackChannel(); });

    auto incomplete = suite.planTestRun(badBuild, allCases, "incomplete", now + seconds{2});
    incomplete.recordMeasurement("fps", 54, now + seconds{2});
    CHECK(incomplete.calculatePassRatio() == 0.0);
    expectError<InvalidTestEvidenceError>([&] { incomplete.finalizeTestRun(now + seconds{3}); });
    expectError<InvalidTestEvidenceError>([&] { incomplete.recordMeasurement("fps", 67, now + seconds{3}); });
    incomplete.recordMeasurement("load", 90, now + seconds{3});
    CHECK(incomplete.calculatePassRatio() == 0.25);

    ReleaseCandidate broken("bad", "1.10.0", badBuild, {gate});
    expectError<InvalidTestEvidenceError>([&] { broken.attachEvidence(incomplete); });
    const auto foreignRun = measure(suite, foreignBuild, "cross-run", now + seconds{3}, 64);
    expectError<InvalidTestEvidenceError>([&] { broken.attachEvidence(foreignRun); });
    expectError<ProjectConflictError>([&] { tracker.fileFromFailure(foreignRun, "fps", BugSeverity::Critical, "foreign"); });
    expectError<ProjectConflictError>([&] { tracker.findReleaseBlockers(*foreignBuild); });
    ReleaseCandidate crossProject("foreign", "2.0", foreignBuild, {gate});
    expectError<ProjectConflictError>([&] { channel.publishCandidate(crossProject, tracker, budget, 10); });
    auto fpsOnly = suite.planTestRun(badBuild, {"fps"}, "partial", now + seconds{3});
    fpsOnly.recordMeasurement("fps", 68, now + seconds{3});
    fpsOnly.finalizeTestRun(now + seconds{3});
    broken.attachEvidence(fpsOnly);
    const auto missing = broken.evaluateCandidate(tracker, budget).front();
    CHECK(missing.coverage.missingCaseIds.size() == 3 && missing.coverage.passRatio == 0.25 &&
           !missing.performanceEvidenceValid && !broken.passedReleaseGates());
    const auto earlierPass = measure(suite, badBuild, "a", now + seconds{4}, 68);
    const auto newerFailure = measure(suite, badBuild, "z", now + seconds{4}, 54);
    broken.attachEvidence(newerFailure);
    broken.attachEvidence(earlierPass);
    expectError<InvalidTestEvidenceError>([&] { broken.attachEvidence(newerFailure); });
    const auto outcome = broken.evaluateCandidate(tracker, budget).front();
    CHECK(outcome.coverage.failedCaseIds.contains("fps") && outcome.coverage.passRatio == 0.75 &&
           outcome.performanceEvidenceValid && outcome.performanceViolations.size() == 1);
    expectError<ReleaseBlockedError>([&] { channel.publishCandidate(broken, tracker, budget, 10); });

    expectError<InvalidTestEvidenceError>([&] { tracker.fileFromFailure(earlierPass, "fps", BugSeverity::Critical, "passed"); });
    auto bug = tracker.fileFromFailure(newerFailure, "fps", BugSeverity::Critical, "BUG-1");
    CHECK(tracker.fileFromFailure(newerFailure, "fps", BugSeverity::Critical, "BUG-DUP") == bug && tracker.reportCount() == 1);
    CHECK(tracker.findReleaseBlockers(*badBuild).front()->id() == "BUG-1");
    auto fix = std::make_shared<DevTask>("fix", project.id(), "Fix FPS", TaskPriority::High, Skill::Programming, 4, day);
    auto wrongTask = std::make_shared<DevTask>("wrong", other.id(), "Wrong project", TaskPriority::Normal, Skill::Programming, 4, day);
    expectError<ProjectConflictError>([&] { bug->attachFixTask(wrongTask); });
    project.backlog().registerTask(fix);
    bug->attachFixTask(fix);
    project.team().assignTask(fix, day);
    fix->startWork(day);
    const Milestone milestone("release", "Release", day, {fix}, day, 4);
    project.planMilestone(milestone);
    const auto fixedBuild = build(project, profile, "fixed", "hash2", now + seconds{5});
    const auto success = measure(suite, fixedBuild, "ok", now + seconds{6}, 67);
    expectError<InvalidTestEvidenceError>([&] { bug->verifyFix(success); });
    CHECK(tracker.findReleaseBlockers(*fixedBuild).size() == 1);
    fix->completeTask({}, day);
    expectError<InvalidTestEvidenceError>([&] { bug->verifyFix(earlierPass); });
    bug->verifyFix(success);
    CHECK(bug->status() == BugStatus::Verified && bug->verifiedBuild() == fixedBuild);
    CHECK(tracker.findReleaseBlockers(*fixedBuild).empty());
    const auto diff = success.results().at("fps").compareBaseline(newerFailure.results().at("fps"));
    CHECK(diff.valueChange == 13 && diff.outcomeChanged);
    const auto normalized = newerFailure.results().at("fps").normalizeDeviation();
    CHECK(normalized.absolute == 6 && normalized.relative && std::abs(*normalized.relative - 0.1) < 1e-9);

    ReleaseCandidate fixed("fixed", "1.10", fixedBuild, {gate, ReleaseGate("additional", {"memory"}, 0.5, false, false)});
    fixed.attachEvidence(success);
    CHECK(fixed.evaluateCandidate(tracker, budget).size() == 2 && fixed.passedReleaseGates());
    CHECK(fixed.id() == "fixed" && fixed.gates().size() == 2 && fixed.status() == CandidateStatus::Approved);
    CHECK(project.checkReleaseReadiness(milestone, fixed).ready());
    expectError<ReleaseBlockedError>([&] { channel.publishCandidate(fixed, tracker, budget, 11); });
    channel.publishCandidate(fixed, tracker, budget, 10);
    CHECK(channel.rollout()->exposurePercent() == 10 && channel.stableCandidate()->version() == "1.9.0");
    expectError<RolloutSampleError>([&] { channel.applyRolloutObservations(1, 99); });
    CHECK(channel.rollout()->exposurePercent() == 10 && !channel.rollout()->lastErrorRate());
    CHECK(channel.applyRolloutObservations(4, 400) == RolloutStatus::Active && channel.rollout()->exposurePercent() == 25);
    CHECK(channel.applyRolloutObservations(20, 400) == RolloutStatus::Paused && channel.rollout()->exposurePercent() == 25);
    expectError<ReleaseBlockedError>([&] { channel.applyRolloutObservations(0, 400); });
    channel.rollbackChannel();
    CHECK(channel.rollout()->status() == RolloutStatus::Cancelled && channel.rollout()->exposurePercent() == 0);
    CHECK(channel.stableCandidate()->version() == "1.9.0");
    channel.publishCandidate(fixed, tracker, budget, 10);
    CHECK(channel.applyRolloutObservations(8, 400) == RolloutStatus::Active);
    completeRollout(channel);
    CHECK(channel.history().size() == 1 && channel.stableCandidate()->version() == "1.10");
    ReleaseCandidate same("same", "1.10.0", fixedBuild, {gate});
    same.attachEvidence(success);
    expectError<ReleaseBlockedError>([&] { channel.publishCandidate(same, tracker, budget, 10); });
    ReleaseCandidate invalidVersion("invalid-ver", "1.", fixedBuild, {gate});
    invalidVersion.attachEvidence(success);
    expectError<ReleaseBlockedError>([&] { channel.publishCandidate(invalidVersion, tracker, budget, 10); });
    channel.rollbackChannel();
    CHECK(channel.history().empty() && !channel.rollout() && channel.stableCandidate()->version() == "1.9.0");

    ReleaseChannel instant("instant", project.id(), "Instant", 100, 10, 0.02, 100);
    instant.publishCandidate(fixed, tracker, budget, 100);
    CHECK(instant.stableCandidate()->version() == "1.10" && instant.rollout()->status() == RolloutStatus::Completed);

    const auto regressionBuild = build(project, profile, "regression", "hash3", now + seconds{7});
    CHECK(tracker.findReleaseBlockers(*regressionBuild).front() == bug);
    const auto regression = measure(suite, regressionBuild, "regression", now + seconds{8}, 53, 200);
    CHECK(tracker.fileFromFailure(regression, "fps", BugSeverity::Critical, "DUPLICATE") == bug);
    CHECK(bug->status() == BugStatus::Open && !bug->verifiedBuild() && !bug->fixTask());
    tracker.fileFromFailure(regression, "load", BugSeverity::Blocker, "BUG-2");
    CHECK(tracker.findReleaseBlockers(*regressionBuild).front()->id() == "BUG-2");
    const std::vector<TestRun> mixed{success, regression};
    expectError<InvalidTestEvidenceError>([&] { gate.inspectTestCoverage(mixed); });

    std::cout << "All 50 production classes linked and release regression scenarios passed\n";
}
