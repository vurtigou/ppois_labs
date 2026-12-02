#include "TestSupport.h"
#include "AssetCatalog.h"
#include "AudioAsset.h"
#include "Backlog.h"
#include "BugTracker.h"
#include "BuildPipeline.h"
#include "Encounter.h"
#include "EnemyArchetype.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "Prefab.h"
#include "Scene.h"
#include "SpawnPoint.h"
#include "Sprint.h"
#include "TestSuite.h"
#include "WorkLog.h"
#include "exceptions.h"

#include <chrono>
#include <iostream>
#include <limits>
#include <utility>

using namespace gamedev;
using namespace std::chrono;

namespace {

const auto monday = sys_days{2026y / November / 30};
const auto wednesday = monday + days{2};

template <class Error, class Operation>
bool rejects(Operation operation)
{
    try {
        operation();
    } catch (const Error&) {
        return true;
    }
    return false;
}

auto task(const std::string& id, const std::string& project, int hours = 4)
{
    return std::make_shared<DevTask>(id, project, id, TaskPriority::Normal, Skill::Programming, hours, wednesday);
}

void attachScene(GameDesign& design, const std::shared_ptr<Scene>& scene)
{
    GameLevel level("level", "Level", scene, "area", "area", true);
    level.registerZone(LevelZone("area", "Area", 4, 4));
    design.registerLevel(std::move(level));
    design.setStartingLevel("level");
    design.setLevelOrder({"level"});
}

bool mandatoryReview()
{
    GameStudio studio("review", "Review studio");
    GameProject::Limits limits;
    limits.minimumReviewers = 1;
    auto& project = studio.openProject("p", "Project", limits);
    auto& ana = studio.registerMember("ana", "Ana", {Skill::Programming}, 20);
    auto& ben = studio.registerMember("ben", "Ben", {Skill::Programming}, 20);
    studio.allocateMember(project, ana, 20);
    auto work = task("work", "p");
    project.team().assignTask(work, monday);
    work->startWork(monday);
    const auto shortage = rejects<CapacityExceededError>([&] { project.team().chooseReviewers(*work, monday); });
    if (!rejects<TaskTransitionError>([&] { work->completeTask({}, monday); })) return false;
    studio.allocateMember(project, ben, 20);
    const auto reviewers = project.team().chooseReviewers(*work, monday);
    const auto stillNeedsApproval = rejects<TaskTransitionError>([&] { work->completeTask({}, monday); });
    work->completeTask({"ben"}, monday);
    return shortage && stillNeedsApproval && reviewers.size() == 1 && work->status() == TaskStatus::Done;
}

bool taskDates()
{
    GameStudio studio("dates", "Dates");
    auto& project = studio.openProject("p", "Project", GameProject::Limits{});
    auto& ana = studio.registerMember("ana", "Ana", {Skill::Programming}, 20);
    studio.allocateMember(project, ana, 20);
    auto work = task("work", "p");
    project.backlog().registerTask(work);
    auto& sprint = project.startSprint(Sprint("sprint", monday, monday + days{1}, 8), {"work"});
    auto member = project.team().assignTask(work, monday);
    work->startWork(wednesday);
    const auto workLog = WorkLog("early", member, work, sys_seconds{monday}, sys_seconds{monday} + hours{1});
    const auto rejectsEarlyLog = rejects<InvalidWorkLogError>([&] { workLog.postWork(); });
    const auto rejectsEarlyClose = rejects<TaskTransitionError>([&] { sprint.closeSprint(monday + days{1}, project.backlog()); });
    if (!rejectsEarlyLog || !rejectsEarlyClose) return false;
    const auto rejectsEarlyCompletion = rejects<TaskTransitionError>([&] { work->completeTask({}, monday + days{1}); });
    WorkLog("correct", member, work, sys_seconds{wednesday}, sys_seconds{wednesday} + hours{1}).postWork();
    work->completeTask({}, wednesday);
    sprint.closeSprint(wednesday, project.backlog());
    return rejectsEarlyCompletion && sprint.completedAt() == wednesday;
}

bool weeklyCapacity()
{
    auto person = std::make_shared<TeamMember>("ana", "Ana", std::set{Skill::Programming}, 10);
    auto first = task("first", "p1", 8);
    auto second = task("second", "p2", 5);
    person->bookTask(first, {"p1", 10}, monday);
    return rejects<CapacityExceededError>([&] { person->bookTask(second, {"p2", 10}, monday); }) &&
           person->freeHours({"p2", 10}, monday) == 2;
}

bool matchingAssetIdentity()
{
    const auto when = sys_seconds{monday};
    AssetCatalog project("p", {"raw"}, AssetBudget(100, 0, 0));
    AssetCatalog foreign("foreign", {"raw"}, AssetBudget(100, 0, 0));
    const auto ours = std::make_shared<GameAsset>("same", "Ours", "raw");
    const auto theirs = std::make_shared<GameAsset>("same", "Theirs", "raw");
    project.registerAsset(ours, AssetRevision("same", 1, when, {1}));
    foreign.registerAsset(theirs, AssetRevision("same", 1, when, {2}));
    auto scene = std::make_shared<Scene>("scene", "Scene", 2, 4, 4);
    const auto prefab = std::make_shared<Prefab>("p", "Prefab", 1, 1, GameAsset::References{theirs});
    scene->placeObject(prefab->instantiate("ref", 0, 0, 1));
    GameDesign design("p");
    attachScene(design, scene);
    const auto without = project.planAssetRemoval("same", design);
    if (!without.affectedSceneIds.empty()) return false;
    scene->placeObject(SceneObject("actual", 1, 0, 1, 1, nullptr, {ours}));
    return project.planAssetRemoval("same", design).affectedSceneIds.contains("scene");
}

bool spawnTime()
{
    const auto enemy = std::make_shared<EnemyArchetype>("g", "Guard", EnemyKind::Melee, 10, 1, 0.0);
    SpawnPoint point("spawn", 1, 1, EnemyKind::Melee, 2, 0);
    point.reserveSpawns(*enemy, 2, 0, 10);
    point.reserveSpawns(*enemy, 1, 20, 10);
    const auto rejectsPastQuery = rejects<SpawnCapacityError>([&] { point.nextAvailableSecond(1, 5); });
    const auto rejectsPastReservation = rejects<SpawnCapacityError>([&] { point.reserveSpawns(*enemy, 1, 5, 4); });
    LevelZone zone("zone", "Zone", 4, 4);
    zone.placeSpawnPoint(point);
    Encounter encounter("e", {{enemy, 1}}, 10, 5, true, false);
    const auto wave = encounter.planWaves(zone, 1.0);
    return rejectsPastQuery && rejectsPastReservation && point.nextAvailableSecond(2, 20) == 30 &&
           wave.front().startSecond == 0;
}

bool fixRequiresNewBuild()
{
    GameStudio studio("bug", "Bug studio");
    GameProject::Limits limits;
    limits.blockingSeverities = {BugSeverity::Critical};
    auto& project = studio.openProject("p", "Project", limits);
    auto& ana = studio.registerMember("ana", "Ana", {Skill::Programming}, 20);
    studio.allocateMember(project, ana, 20);
    attachScene(project.design(), std::make_shared<Scene>("scene", "Scene", 1, 4, 4));
    PlatformTarget target("pc", "x64", {}, {CompressionMode::None}, {OptimizationMode::Release}, 10000);
    BuildProfile profile("p", target, OptimizationMode::Release, {}, CompressionMode::None);
    TestSuite suite("test", "Test", {}, PerformanceBudget(target, 60, 100, 1000, 10));
    suite.registerCase(GameTestCase("fps", "FPS", {}, TestMetric::FramesPerSecond, MetricComparator::AtLeast, 60, {}));

    const auto run = [&](const std::string& id, sys_days date, double fps) {
        const auto when = sys_seconds{date};
        project.pipeline().queueBuild(SourceRevision(id, {}, when), profile, project.design(), project.assetCatalog(), 0, when);
        auto observed = suite.planTestRun(project.pipeline().runNextBuild(when), {"fps"}, id, when + days{3});
        observed.recordMeasurement("fps", fps, when + days{3});
        observed.finalizeTestRun(when + days{3});
        return observed;
    };
    const auto broken = run("broken", monday, 54);
    const auto stale = run("stale", monday + days{1}, 67);
    auto bug = project.bugTracker().fileFromFailure(broken, "fps", BugSeverity::Critical, "BUG");
    auto fix = task("fix", "p");
    bug->attachFixTask(fix);
    project.team().assignTask(fix, monday);
    fix->startWork(wednesday);
    fix->completeTask({}, wednesday);
    if (!rejects<InvalidTestEvidenceError>([&] { bug->verifyFix(stale); })) return false;
    const auto fixed = run("fixed", wednesday, 67);
    bug->verifyFix(fixed);
    return bug->verifiedBuild().get() == &fixed.build();
}

bool audioBitrate()
{
    AudioAsset integral("a", "A", "raw", 8, 1, 1, 8);
    AudioAsset fractional("b", "B", "raw", 0.1, 1, 1, 8);
    const auto bytes = std::numeric_limits<std::uint64_t>::max() - 1;
    return integral.fitAudioBitrate(bytes) == bytes && fractional.fitAudioBitrate(600) == 48000;
}

} // namespace

void testRegressions()
{
    CHECK(mandatoryReview());
    CHECK(taskDates());
    CHECK(weeklyCapacity());
    CHECK(matchingAssetIdentity());
    CHECK(spawnTime());
    CHECK(fixRequiresNewBuild());
    CHECK(audioBitrate());
    const auto end = sys_seconds::max();
    CHECK(WorkLog("edge", {}, {}, end - seconds{1}, end).splitHoursByDay().size() == 1);
}
