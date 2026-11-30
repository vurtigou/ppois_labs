#include "DevTask.h"

#include "exceptions.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace gamedev {
namespace {

bool reachesTask(const DevTask& prerequisite, std::string_view targetId)
{
    std::vector<const DevTask*> pending{&prerequisite};
    std::set<const DevTask*> visited;
    while (!pending.empty()) {
        const auto* task = pending.back();
        pending.pop_back();
        if (task->id() == targetId) {
            return true;
        }
        if (visited.insert(task).second) {
            for (const auto& dependency : task->dependencies()) {
                pending.push_back(dependency.predecessor().get());
            }
        }
    }
    return false;
}

} // namespace

DevTask::DevTask(std::string id,
                 std::string projectId,
                 std::string title,
                 TaskPriority priority,
                 Skill requiredSkill,
                 int estimatedHours,
                 std::chrono::sys_days dueDate)
    : id_(std::move(id)),
      projectId_(std::move(projectId)),
      title_(std::move(title)),
      priority_(priority),
      requiredSkill_(requiredSkill),
      estimatedHours_(estimatedHours),
      dueDate_(dueDate)
{
    if (id_.empty() || projectId_.empty() || title_.empty()) {
        throw ProjectConflictError("A task requires an ID, a project ID and a title");
    }
    if (estimatedHours_ <= 0) {
        throw CapacityExceededError("The task estimate must be positive");
    }
}

const std::string& DevTask::id() const noexcept
{
    return id_;
}

const std::string& DevTask::projectId() const noexcept
{
    return projectId_;
}

TaskPriority DevTask::priority() const noexcept
{
    return priority_;
}

Skill DevTask::requiredSkill() const noexcept
{
    return requiredSkill_;
}

int DevTask::estimatedHours() const noexcept
{
    return estimatedHours_;
}

std::chrono::sys_days DevTask::dueDate() const noexcept
{
    return dueDate_;
}

std::optional<std::chrono::sys_days> DevTask::plannedWeek() const noexcept
{
    return plannedWeek_;
}

TaskStatus DevTask::status() const noexcept
{
    return status_;
}

std::optional<std::chrono::sys_days> DevTask::completedOn() const noexcept
{
    return completedOn_;
}

std::shared_ptr<TeamMember> DevTask::assignee() const noexcept
{
    return assignee_.lock();
}

const std::set<std::string>& DevTask::reviewerIds() const noexcept
{
    static const std::set<std::string> noReviewers;
    return reviewerIds_ ? *reviewerIds_ : noReviewers;
}

const std::vector<TaskDependency>& DevTask::dependencies() const noexcept
{
    return dependencies_;
}

const std::vector<WorkLog>& DevTask::workLogs() const noexcept
{
    return workLogs_;
}

void DevTask::addPrerequisite(const std::shared_ptr<const DevTask>& prerequisite, int lagDays)
{
    const auto self = weak_from_this().lock();
    if (!self || !prerequisite || prerequisite->projectId() != projectId_) {
        throw ProjectConflictError("A dependency requires managed tasks from the same project");
    }
    if (lagDays < 0 || status_ == TaskStatus::InProgress || status_ == TaskStatus::Done) {
        throw TaskTransitionError("Dependencies require a nonnegative lag and a task that has not started");
    }
    if (reachesTask(*prerequisite, id_)) {
        throw DependencyCycleError("Adding this prerequisite would create a cycle");
    }
    const auto duplicate = [&](const TaskDependency& dependency) {
        return dependency.predecessor()->id() == prerequisite->id();
    };
    if (std::ranges::any_of(dependencies_, duplicate)) {
        throw TaskTransitionError("This prerequisite has already been added");
    }
    dependencies_.emplace_back(prerequisite, self, lagDays);
}

void DevTask::startWork(std::chrono::sys_days onDate)
{
    if (status_ != TaskStatus::Assigned) {
        throw TaskTransitionError("Only an assigned task can be started");
    }
    checkStartConditions(onDate);
    startedOn_ = onDate;
    status_ = TaskStatus::InProgress;
}

void DevTask::completeTask(const std::set<std::string>& approvals, std::chrono::sys_days onDate)
{
    if (status_ != TaskStatus::InProgress || !reviewerIds_ || approvals != *reviewerIds_) {
        throw TaskTransitionError("Completing a task requires reviewer selection when mandatory and all assigned approvals");
    }
    checkStartConditions(onDate);
    if (hasActivityAfter(onDate)) {
        throw TaskTransitionError("A task cannot be completed before its start or recorded work");
    }
    status_ = TaskStatus::Done;
    completedOn_ = onDate;
}

void DevTask::checkStartConditions(std::chrono::sys_days onDate) const
{
    if (assignee_.expired() || !plannedWeek_ || onDate < *plannedWeek_) {
        throw TaskTransitionError("This date requires an active assignment and its planned week");
    }
    const auto blocks = [onDate](const auto& dependency) { return dependency.blocksStart(onDate); };
    if (std::ranges::any_of(dependencies_, blocks)) {
        throw TaskTransitionError("A prerequisite or its lag still blocks this task");
    }
}

bool DevTask::hasActivityAfter(std::chrono::sys_days onDate) const
{
    const auto isLater = [onDate](const WorkLog& entry) { return entry.lastWorkedDay() > onDate; };
    return (startedOn_ && *startedOn_ > onDate) || (completedOn_ && *completedOn_ > onDate) ||
           std::ranges::any_of(workLogs_, isLater);
}

void DevTask::assignTo(const std::shared_ptr<TeamMember>& member, std::chrono::sys_days week)
{
    if (!member || status_ != TaskStatus::Ready) {
        throw TaskTransitionError("Only a ready task can receive an assignee");
    }
    reviewerIds_.emplace();
    assignee_ = member;
    plannedWeek_ = week;
    status_ = TaskStatus::Assigned;
}

void DevTask::setReviewerIds(std::set<std::string> reviewerIds) noexcept
{
    reviewerIds_.emplace(std::move(reviewerIds));
}

void DevTask::returnToBacklog() noexcept
{
    assignee_.reset();
    plannedWeek_.reset();
    startedOn_.reset();
    reviewerIds_.reset();
    status_ = TaskStatus::Ready;
}

} // namespace gamedev
