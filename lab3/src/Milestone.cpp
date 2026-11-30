#include "Milestone.h"

#include "DevTask.h"
#include "exceptions.h"

#include <algorithm>
#include <compare>
#include <cstdint>
#include <map>
#include <utility>

namespace gamedev {
namespace {

constexpr std::int64_t workdaysPerWeek = 5;
constexpr std::int64_t weekendDays = 2;

struct WorkPoint {
    std::chrono::sys_days date;
    int usedHours;

    auto operator<=>(const WorkPoint&) const = default;
};

struct ScheduledTask {
    WorkPoint finish;
    const DevTask* criticalPredecessor;
};

using Schedule = std::map<const DevTask*, ScheduledTask>;

std::chrono::sys_days nextWorkday(std::chrono::sys_days date)
{
    const auto index = std::chrono::weekday{date}.iso_encoding();
    if (index <= workdaysPerWeek) {
        return date;
    }
    return date + std::chrono::days{workdaysPerWeek + weekendDays + 1 - index};
}

WorkPoint addWork(WorkPoint start, int duration, int hoursPerDay)
{
    const auto date = nextWorkday(start.date);
    const auto lastHour = static_cast<std::int64_t>(start.usedHours) + duration - 1;
    const auto workdays = lastHour / hoursPerDay;
    const auto weekdayIndex = std::chrono::weekday{date}.iso_encoding() - std::chrono::Monday.iso_encoding();
    const auto crossedWeekends = (weekdayIndex + workdays) / workdaysPerWeek;
    return {date + std::chrono::days{workdays + crossedWeekends * weekendDays}, static_cast<int>(lastHour % hoursPerDay + 1)};
}

bool takesPriority(WorkPoint candidate, const DevTask& task, WorkPoint current, const DevTask* selected)
{
    return candidate > current || (candidate == current && (!selected || task.id() < selected->id()));
}

ScheduledTask scheduleTask(const DevTask& task, WorkPoint baseline, int hoursPerDay, const Schedule& schedule)
{
    if (const auto completedOn = task.completedOn()) {
        return {{*completedOn, 0}, nullptr};
    }

    const DevTask* criticalPredecessor = nullptr;
    auto start = baseline;
    for (const auto& dependency : task.dependencies()) {
        const auto& predecessor = dependency.predecessor();
        const auto finish = schedule.at(predecessor.get()).finish;
        const WorkPoint available{
            dependency.earliestStart(finish.date), dependency.lagDays() == 0 ? finish.usedHours : 0};
        if (takesPriority(available, *predecessor, start, criticalPredecessor)) {
            start = available;
            criticalPredecessor = predecessor.get();
        }
    }
    return {addWork(start, task.estimatedHours(), hoursPerDay), criticalPredecessor};
}

void scheduleDependencies(const DevTask& root, WorkPoint baseline, int hoursPerDay, Schedule& schedule)
{
    std::set<const DevTask*> visiting;
    std::vector<std::pair<const DevTask*, bool>> pending{{&root, false}};
    while (!pending.empty()) {
        const auto [task, dependenciesVisited] = pending.back();
        pending.pop_back();
        if (schedule.contains(task)) {
            continue;
        }
        if (dependenciesVisited) {
            schedule.emplace(task, scheduleTask(*task, baseline, hoursPerDay, schedule));
            visiting.erase(task);
            continue;
        }
        if (!visiting.insert(task).second) {
            throw DependencyCycleError("The milestone cannot be scheduled because its tasks contain a dependency cycle");
        }
        pending.emplace_back(task, true);
        for (const auto& edge : task->dependencies()) {
            pending.emplace_back(edge.predecessor().get(), false);
        }
    }
}

std::vector<std::string> criticalPath(const DevTask* task, const Schedule& schedule)
{
    std::vector<std::string> path;
    while (task) {
        path.push_back(task->id());
        task = schedule.at(task).criticalPredecessor;
    }
    std::ranges::reverse(path);
    return path;
}

} // namespace

Milestone::Milestone(std::string id,
                     std::string name,
                     std::chrono::sys_days deadline,
                     std::set<std::shared_ptr<DevTask>> requiredTasks,
                     std::chrono::sys_days baselineStart,
                     int workHoursPerDay)
    : id_(std::move(id)),
      name_(std::move(name)),
      deadline_(deadline),
      requiredTasks_(std::move(requiredTasks)),
      baselineStart_(baselineStart),
      workHoursPerDay_(workHoursPerDay)
{
    if (id_.empty() || name_.empty() || requiredTasks_.contains(nullptr)) {
        throw ProjectConflictError("A milestone requires an ID, a name and valid task references");
    }
    if (workHoursPerDay_ <= 0) {
        throw CapacityExceededError("The milestone requires a positive daily work budget");
    }
}

const std::string& Milestone::id() const noexcept
{
    return id_;
}

const std::set<std::shared_ptr<DevTask>>& Milestone::requiredTasks() const noexcept
{
    return requiredTasks_;
}

int Milestone::workHoursPerDay() const noexcept
{
    return workHoursPerDay_;
}

Milestone::Forecast Milestone::forecastFinish() const
{
    const WorkPoint start{baselineStart_, 0};
    auto finish = start;
    const DevTask* finalTask = nullptr;
    Schedule schedule;
    for (const auto& task : requiredTasks_) {
        scheduleDependencies(*task, start, workHoursPerDay_, schedule);
        const auto taskFinish = schedule.at(task.get()).finish;
        if (!finalTask || takesPriority(taskFinish, *task, finish, finalTask)) {
            finalTask = task.get();
            finish = taskFinish;
        }
    }
    return {finish.date, criticalPath(finalTask, schedule)};
}

std::chrono::days Milestone::deadlineSlackDays() const
{
    return deadline_ - forecastFinish().finishDate;
}

} // namespace gamedev
