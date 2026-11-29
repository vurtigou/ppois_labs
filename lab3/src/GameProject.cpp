#include "GameProject.h"

#include "AssetBudget.h"
#include "AssetCatalog.h"
#include "Backlog.h"
#include "BugTracker.h"
#include "BuildPipeline.h"
#include "DevTask.h"
#include "GameBuild.h"
#include "GameDesign.h"
#include "Milestone.h"
#include "ReleaseCandidate.h"
#include "ReleaseChannel.h"
#include "Sprint.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {
namespace {

constexpr std::int64_t workdaysPerWeek = 5;

} // namespace

GameProject::GameProject(std::string id, std::string name, const Limits& limits)
    : id_(std::move(id)),
      name_(std::move(name)),
      team_(id_, name_, limits.minimumReviewers),
      backlog_(std::make_unique<Backlog>(id_, limits.priorityWeights)),
      design_(std::make_unique<GameDesign>(id_)),
      assetCatalog_(std::make_unique<AssetCatalog>(
          id_, limits.allowedAssetFormats,
          AssetBudget(limits.maxTotalAssetBytes, limits.maxTextureMemoryBytes, limits.maxAudioBytes, limits.formatByteCaps))),
      pipeline_(std::make_unique<BuildPipeline>(id_, limits.buildCacheBytes)),
      bugTracker_(std::make_unique<BugTracker>(id_, limits.blockingSeverities, limits.severityWeights))
{
}

GameProject::~GameProject() = default;

bool GameProject::ReleaseReadiness::ready() const noexcept
{
    return unfinishedTaskIds.empty() && gatesPassed;
}

const std::string& GameProject::id() const noexcept
{
    return id_;
}

const std::string& GameProject::name() const noexcept
{
    return name_;
}

DevelopmentTeam& GameProject::team() noexcept
{
    return team_;
}

Backlog& GameProject::backlog() noexcept
{
    return *backlog_;
}

GameDesign& GameProject::design() noexcept
{
    return *design_;
}

AssetCatalog& GameProject::assetCatalog() noexcept
{
    return *assetCatalog_;
}

BuildPipeline& GameProject::pipeline() noexcept
{
    return *pipeline_;
}

BugTracker& GameProject::bugTracker() noexcept
{
    return *bugTracker_;
}

Sprint& GameProject::startSprint(const Sprint& sprint, const std::vector<std::string>& taskIds)
{
    validateSprint(sprint);
    auto scheduled = std::make_unique<Sprint>(sprint.id_, sprint.startsAt_, sprint.endsAt_, sprint.capacityHours_);
    sprints_.reserve(sprints_.size() + 1);
    scheduled->tasks_ = backlog_->reserveTasks(taskIds, sprint.capacityHours_);
    sprints_.push_back(std::move(scheduled));
    return *sprints_.back();
}

GameProject::MilestonePlan GameProject::planMilestone(const Milestone& milestone)
{
    validateMilestone(milestone);
    auto plan = milestone.forecastFinish();
    milestones_.push_back(std::make_unique<Milestone>(milestone));
    return {plan.finishDate, std::move(plan.criticalTaskIds)};
}

GameProject::ReleaseReadiness GameProject::checkReleaseReadiness(
    const Milestone& milestone, const ReleaseCandidate& candidate) const
{
    const auto* scheduled = findMilestone(milestone.id());
    const auto& build = candidate.build();
    if (!scheduled || scheduled->requiredTasks() != milestone.requiredTasks() || build.projectId() != id_) {
        throw ProjectConflictError("The milestone and candidate build must belong to this project");
    }

    ReleaseReadiness result{build.id(), {}, candidate.passedReleaseGates()};
    for (const auto& task : scheduled->requiredTasks()) {
        if (task->status() != TaskStatus::Done) {
            result.unfinishedTaskIds.push_back(task->id());
        }
    }
    std::sort(result.unfinishedTaskIds.begin(), result.unfinishedTaskIds.end());
    return result;
}

const Milestone* GameProject::findMilestone(std::string_view milestoneId) const
{
    const auto found = std::find_if(milestones_.begin(), milestones_.end(), [milestoneId](const auto& milestone) {
        return milestone->id() == milestoneId;
    });
    return found == milestones_.end() ? nullptr : found->get();
}

void GameProject::validateSprint(const Sprint& sprint) const
{
    if (sprint.completedAt_ || !sprint.tasks_.empty()) {
        throw TaskTransitionError("Only an unstarted sprint can be scheduled");
    }
    for (const auto& scheduled : sprints_) {
        if (scheduled->id_ == sprint.id_) {
            throw ProjectConflictError("The sprint ID is already in use");
        }
        if (!scheduled->completedAt_ && sprint.startsAt_ <= scheduled->endsAt_ && scheduled->startsAt_ <= sprint.endsAt_) {
            throw TaskTransitionError("The sprint overlaps an active sprint");
        }
    }
}

void GameProject::validateMilestone(const Milestone& milestone) const
{
    if (findMilestone(milestone.id())) {
        throw ProjectConflictError("The milestone ID is already in use");
    }
    for (const auto& task : milestone.requiredTasks()) {
        if (!task || task->projectId() != id_ || backlog_->findTask(task->id()) != task) {
            throw ProjectConflictError("All milestone tasks must exist in this project's backlog");
        }
    }
    const auto workHoursPerDay = milestone.workHoursPerDay();
    if (workHoursPerDay <= 0 || workHoursPerDay * workdaysPerWeek > team_.weeklyCapacity()) {
        throw CapacityExceededError("The milestone work budget exceeds the team's weekly allocation");
    }
}

} // namespace gamedev
