#include "TeamMember.h"

#include "DevTask.h"
#include "WorkLog.h"
#include "exceptions.h"

#include <algorithm>
#include <map>
#include <utility>

namespace gamedev {
namespace {

std::chrono::sys_days weekStart(std::chrono::sys_days date)
{
    const auto weekday = std::chrono::weekday{date};
    return date - std::chrono::days{weekday.iso_encoding() - std::chrono::Monday.iso_encoding()};
}

bool isActive(const DevTask& task)
{
    return task.status() == TaskStatus::Assigned || task.status() == TaskStatus::InProgress;
}

} // namespace

TeamMember::TeamMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours)
    : id_(std::move(id)), name_(std::move(name)), skills_(std::move(skills)), weeklyCapacityHours_(weeklyCapacityHours)
{
    if (id_.empty() || name_.empty()) {
        throw ProjectConflictError("A team member requires an ID and name");
    }
    if (weeklyCapacityHours_ < 0) {
        throw CapacityExceededError("Weekly capacity cannot be negative");
    }
}

const std::string& TeamMember::id() const noexcept
{
    return id_;
}

const std::string& TeamMember::name() const noexcept
{
    return name_;
}

int TeamMember::weeklyCapacityHours() const noexcept
{
    return weeklyCapacityHours_;
}

bool TeamMember::hasSkill(Skill skill) const
{
    return skills_.contains(skill);
}

std::int64_t TeamMember::freeHours(const ProjectAllocation& projectAllocation, std::chrono::sys_days week) const
{
    const auto start = weekStart(week);
    std::int64_t projectFree = projectAllocation.weeklyHours;
    std::int64_t personalFree = weeklyCapacityHours_;
    for (const auto& reference : committedTasks_) {
        const auto task = reference.lock();
        if (!task || task->assignee().get() != this || !isActive(*task) || task->plannedWeek() != start) {
            continue;
        }
        personalFree -= task->estimatedHours();
        if (task->projectId() == projectAllocation.projectId) {
            projectFree -= task->estimatedHours();
        }
    }
    return std::min(projectFree, personalFree);
}

void TeamMember::bookTask(
    const std::shared_ptr<DevTask>& task, const ProjectAllocation& projectAllocation, std::chrono::sys_days week)
{
    if (!task || task->projectId() != projectAllocation.projectId) {
        throw ProjectConflictError("The task belongs to a different project");
    }
    const auto self = weak_from_this().lock();
    if (!self || task->status() != TaskStatus::Ready) {
        throw TaskTransitionError("The task must be ready and the assignee must be registered as a shared member");
    }
    if (!hasSkill(task->requiredSkill()) || projectAllocation.weeklyHours > weeklyCapacityHours_ ||
        freeHours(projectAllocation, week) < task->estimatedHours()) {
        throw CapacityExceededError("The assignee lacks the skill or available hours for this task");
    }

    const auto [position, inserted] = committedTasks_.insert(task);
    try {
        task->assignTo(self, weekStart(week));
    } catch (...) {
        if (inserted) {
            committedTasks_.erase(position);
        }
        throw;
    }
}

void TeamMember::releaseTask(const std::shared_ptr<DevTask>& task) noexcept
{
    const auto position = committedTasks_.find(task);
    // Keep access to this member's recorded intervals after the task returns to the backlog.
    const auto hasWorkHistory = [this](const WorkLog& entry) { return entry.member_.lock().get() == this; };
    if (position != committedTasks_.end() && std::ranges::none_of(task->workLogs(), hasWorkHistory)) {
        committedTasks_.erase(position);
    }
}

std::int64_t TeamMember::peakCommittedHours(std::string_view projectId) const
{
    std::map<std::chrono::sys_days, std::int64_t> hoursByWeek;
    std::int64_t peak = 0;
    for (const auto& reference : committedTasks_) {
        const auto task = reference.lock();
        if (task && task->assignee().get() == this && task->projectId() == projectId && isActive(*task) && task->plannedWeek()) {
            auto& hours = hoursByWeek[*task->plannedWeek()];
            hours += task->estimatedHours();
            peak = std::max(peak, hours);
        }
    }
    return peak;
}

} // namespace gamedev
