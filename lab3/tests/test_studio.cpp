#include "Backlog.h"
#include "GameStudio.h"
#include "Milestone.h"
#include "Sprint.h"
#include "WorkLog.h"
#include "exceptions.h"
#include "ReleaseCandidate.h"
#include "GameBuild.h"
#include "BugTracker.h"

#include "TestSupport.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <utility>

using namespace gamedev;
using namespace std::chrono;

using lab3test::expectError;

namespace {

auto task(std::string id, std::string projectId, int hours, sys_days due, TaskPriority priority = TaskPriority::Normal)
{
    return std::make_shared<DevTask>(id, std::move(projectId), id, priority, Skill::Art, hours, due);
}

auto ids(const std::vector<std::shared_ptr<DevTask>>& tasks)
{
    std::vector<std::string> result;
    for (const auto& item : tasks) {
        result.push_back(item->id());
    }
    return result;
}

} // namespace

void testStudio()
{
    const sys_days monday = 2026y / November / 30;
    const auto tuesday = monday + days{1};
    const auto wednesday = monday + days{2};
    const auto friday = monday + days{4};
    const auto nextMonday = monday + weeks{1};

    GameProject::Limits limits;
    limits.minimumReviewers = 1;
    limits.priorityWeights = {{TaskPriority::Normal, 5}, {TaskPriority::High, 20}, {TaskPriority::Low, 4}};
    GameStudio studio("studio", "Studio");
    auto& project = studio.openProject("game", "Game", limits);
    auto& other = studio.openProject("other", "Other", limits);
    auto& ana = studio.registerMember("ana", "Ana", {Skill::Art}, 30);
    auto& eva = studio.registerMember("eva", "Eva", {Skill::Art}, 20);
    studio.allocateMember(project, ana, 20);
    studio.allocateMember(project, eva, 20);
    studio.allocateMember(other, ana, 10);
    CHECK(studio.id() == "studio" && studio.name() == "Studio" && project.name() == "Game" && ana.name() == "Ana");
    const auto capacity = studio.weeklyCapacityReport();
    CHECK(capacity.at("ana").allocatedHours == 30 && capacity.at("ana").freeHours == 0);
    CHECK(capacity.at("eva").allocatedHours == 20);
    expectError<ProjectConflictError>([&] { studio.openProject("game", "Duplicate", limits); });
    expectError<ProjectConflictError>([&] { studio.registerMember("ana", "Duplicate", {Skill::Art}, 30); });
    expectError<CapacityExceededError>([&] { studio.allocateMember(project, ana, 21); });
    expectError<ProjectConflictError>([&] { studio.rebalanceAllocations(ana, {{"unknown", 5}}); });
    expectError<CapacityExceededError>([&] { studio.rebalanceAllocations(ana, {{"game", -1}}); });
    expectError<CapacityExceededError>([&] { studio.rebalanceAllocations(ana, {{"game", 31}}); });
    GameStudio outsider("outside", "Outside");
    auto& foreignProject = outsider.openProject("foreign", "Foreign", limits);
    auto& stranger = outsider.registerMember("ana", "Stranger", {Skill::Art}, 20);
    expectError<ProjectConflictError>([&] { studio.allocateMember(foreignProject, ana, 10); });
    expectError<ProjectConflictError>([&] { studio.allocateMember(project, stranger, 10); });

    auto first = task("first", "game", 8, friday);
    auto second = task("second", "game", 6, friday);
    auto firstHigh = task("a", "game", 3, tuesday, TaskPriority::High);
    auto secondHigh = task("b", "game", 3, tuesday, TaskPriority::High);
    auto lateHigh = task("c", "game", 3, friday, TaskPriority::High);
    auto side = task("side", "other", 4, friday);

    second->addPrerequisite(first, 2);
    lateHigh->addPrerequisite(second, 0);
    expectError<DependencyCycleError>([&] { first->addPrerequisite(lateHigh, 0); });
    expectError<DependencyCycleError>([&] { first->addPrerequisite(first, 0); });
    expectError<TaskTransitionError>([&] { second->addPrerequisite(first, 2); });
    expectError<TaskTransitionError>([&] { first->addPrerequisite(second, -1); });
    expectError<ProjectConflictError>([&] { first->addPrerequisite(side, 0); });
    CHECK(first->dependencies().empty());

    auto& backlog = project.backlog();
    for (const auto& item : {first, second, firstHigh, secondHigh, lateHigh}) {
        backlog.registerTask(item);
    }
    other.backlog().registerTask(side);
    expectError<ProjectConflictError>([&] { backlog.registerTask(side); });
    expectError<ProjectConflictError>([&] { backlog.registerTask(first); });
    CHECK((ids(backlog.rankReadyTasks(monday)) == std::vector<std::string>{"a", "b", "first"}));
    expectError<TaskTransitionError>([&] { backlog.reserveTasks({"second"}, 20); });
    expectError<CapacityExceededError>([&] { backlog.reserveTasks({"first", "second"}, 13); });
    expectError<ProjectConflictError>([&] { backlog.reserveTasks({"first", "first"}, 30); });
    CHECK((ids(backlog.rankReadyTasks(monday)) == std::vector<std::string>{"a", "b", "first"}));

    auto& sprint = project.startSprint(Sprint("s1", monday, friday, 20), {"second", "first"});
    CHECK(sprint.id() == "s1" && (ids(sprint.tasks()) == std::vector<std::string>{"second", "first"}));
    expectError<ProjectConflictError>([&] { project.startSprint(Sprint("s1", monday, friday, 20), {}); });
    expectError<TaskTransitionError>([&] { project.startSprint(Sprint("overlap", tuesday, nextMonday, 20), {}); });
    expectError<TaskTransitionError>([&] { sprint.closeSprint(wednesday, backlog); });
    CHECK(sprint.forecastHours().unallocatedHours == 6);
    expectError<ProjectConflictError>([&] { backlog.releaseTasks({first, firstHigh}); });
    expectError<TaskTransitionError>([&] { backlog.reserveTasks({"first"}, 20); });
    CHECK((ids(backlog.rankReadyTasks(monday)) == std::vector<std::string>{"a", "b"}));

    Milestone milestone("m", "Demo", tuesday, {second}, monday, 8);
    const auto initialForecast = project.planMilestone(milestone);
    CHECK(initialForecast.finishDate == wednesday && milestone.deadlineSlackDays() == days{-1});
    CHECK((initialForecast.criticalTaskIds == std::vector<std::string>{"first", "second"}));
    const auto now = sys_seconds{monday};
    const PlatformTarget target("desktop", "x64", {}, {CompressionMode::None}, {OptimizationMode::Release}, 100);
    const BuildProfile profile("dev", target, OptimizationMode::Release, {}, CompressionMode::None);
    const BuildManifest manifest("game", SourceRevision("new", {}, now), profile, 1, {1}, {}, {});
    auto bundle = std::make_shared<const BuildArtifact::Bundle>(BuildArtifact::Bundle{
        BuildArtifact("game", {1}, manifest.calculateBuildKey())});
    const auto build = std::make_shared<const GameBuild>("build", "game", 1, manifest, bundle, now);
    ReleaseCandidate candidate("candidate", "1.0", build, {ReleaseGate("gate", {}, 0, false, false)});
    candidate.evaluateCandidate(project.bugTracker(), PerformanceBudget(target, 0, 0, 0, 0));
    CHECK(!project.checkReleaseReadiness(milestone, candidate).ready());

    const auto assigneeFirst = project.team().assignTask(first, monday);
    const auto assigneeSecond = project.team().assignTask(second, monday);
    CHECK(assigneeFirst.get() == &ana && assigneeSecond.get() == &eva);
    expectError<CapacityExceededError>([&] { studio.rebalanceAllocations(ana, {{"game", 7}, {"other", 10}}); });
    CHECK(studio.weeklyCapacityReport().at("ana").allocatedHours == 30);
    expectError<TaskTransitionError>([&] { project.team().assignTask(first, monday); });
    expectError<ProjectConflictError>([&] { project.team().assignTask(side, monday); });
    CHECK(project.team().chooseReviewers(*first, monday).front().get() == &eva);
    CHECK(first->reviewerIds() == std::set<std::string>{"eva"});
    expectError<TaskTransitionError>([&] { second->startWork(monday); });
    expectError<TaskTransitionError>([&] { first->completeTask({"eva"}, monday); });
    first->startWork(monday);

    const auto start = sys_seconds{monday} + hours{23} + minutes{30};
    const auto stop = sys_seconds{tuesday} + hours{1};
    WorkLog overnight("overnight", assigneeFirst, first, start, stop);
    CHECK(overnight.splitHoursByDay().at(monday) == 0.5);
    CHECK(overnight.splitHoursByDay().at(tuesday) == 1.0);
    expectError<InvalidWorkLogError>([&] { WorkLog("wrongMember", assigneeSecond, first, start, stop).postWork(); });
    expectError<InvalidWorkLogError>([&] { WorkLog("reverse", assigneeFirst, first, stop, start).postWork(); });
    overnight.postWork();
    expectError<InvalidWorkLogError>([&] { overnight.postWork(); });
    CHECK(sprint.forecastHours().remainingHours == 12.5);

    const auto sideAssignee = other.team().assignTask(side, monday);
    CHECK(sideAssignee == assigneeFirst);
    side->startWork(monday);
    expectError<InvalidWorkLogError>([&] {
        WorkLog("crossProject", sideAssignee, side, stop - minutes{10}, stop + minutes{10}).postWork();
    });
    WorkLog("adjacent", sideAssignee, side, stop, stop + hours{1}).postWork();
    expectError<TaskTransitionError>([&] { first->completeTask({}, tuesday); });
    expectError<TaskTransitionError>([&] { first->completeTask({"eva"}, monday); });
    CHECK(first->status() == TaskStatus::InProgress && !first->completedOn());
    first->completeTask({"eva"}, tuesday);
    CHECK(second->dependencies().front().blocksStart(wednesday));
    expectError<TaskTransitionError>([&] { second->startWork(wednesday); });
    second->startWork(wednesday + days{1});

    const auto timedSecond = sys_seconds{wednesday + days{1}} + hours{10};
    WorkLog("preserved", assigneeSecond, second, timedSecond, timedSecond + hours{2}).postWork();
    sprint.closeSprint(friday, backlog);
    CHECK(sprint.completedAt() == friday && second->status() == TaskStatus::Ready);
    CHECK(second->workLogs().size() == 1 && eva.freeHours({"game", 20}, monday) == 20);
    CHECK((ids(backlog.rankReadyTasks(wednesday)) == std::vector<std::string>{"a", "b"}));
    CHECK((ids(backlog.rankReadyTasks(friday)) == std::vector<std::string>{"a", "b", "second"}));

    studio.rebalanceAllocations(eva, {{"game", 10}, {"other", 10}});
    const auto previousTaskAssignee = project.team().assignTask(second, monday);
    CHECK(previousTaskAssignee.get() == &ana && eva.freeHours({"game", 10}, monday) == 10);
    second->startWork(friday);
    const auto historicalOther = task("evawork", "other", 4, friday);
    other.backlog().registerTask(historicalOther);
    const auto assignedEva = other.team().assignTask(historicalOther, monday);
    CHECK(assignedEva.get() == &eva);
    historicalOther->startWork(wednesday);
    expectError<InvalidWorkLogError>([&] {
        WorkLog("overlapAfterReassign", assignedEva, historicalOther, timedSecond + minutes{30}, timedSecond + hours{1}).postWork();
    });
    project.team().chooseReviewers(*second, monday);
    second->completeTask({"eva"}, friday);
    CHECK(project.checkReleaseReadiness(milestone, candidate).ready());
    CHECK(milestone.forecastFinish().finishDate == friday);
    studio.allocateMember(project, eva, 0);
    CHECK(studio.weeklyCapacityReport().at("eva").allocatedHours == 10);

    auto fork = task("fork", "game", 8, friday);
    auto left = task("left", "game", 4, friday);
    auto right = task("right", "game", 4, friday);
    auto join = task("join", "game", 2, friday);
    left->addPrerequisite(fork, 0);
    right->addPrerequisite(fork, 0);
    join->addPrerequisite(right, 0);
    join->addPrerequisite(left, 0);
    Milestone branching("branches", "Branching", nextMonday, {join}, friday, 8);
    const auto branchingForecast = branching.forecastFinish();
    CHECK(branchingForecast.finishDate == nextMonday);
    CHECK((branchingForecast.criticalTaskIds == std::vector<std::string>{"fork", "left", "join"}));
    CHECK(branching.deadlineSlackDays() == days{0});

    std::cout << "Part 1 and part 2 integration passed\n";
}
