#include "Sprint.h"

#include "Backlog.h"
#include "DevTask.h"
#include "TeamMember.h"
#include "WorkLog.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {
namespace {

double loggedHours(const DevTask& task, std::optional<std::chrono::sys_days> cutoff)
{
    double total = 0.0;
    for (const auto& entry : task.workLogs()) {
        for (const auto& [day, hours] : entry.splitHoursByDay()) {
            if (!cutoff || day <= *cutoff) {
                total += hours;
            }
        }
    }
    return total;
}

bool wasComplete(const DevTask& task, std::optional<std::chrono::sys_days> cutoff)
{
    const auto completedOn = task.completedOn();
    return task.status() == TaskStatus::Done && (!cutoff || (completedOn && *completedOn <= *cutoff));
}

} // namespace

Sprint::Sprint(std::string id, std::chrono::sys_days startsAt, std::chrono::sys_days endsAt, int capacityHours)
    : id_(std::move(id)), startsAt_(startsAt), endsAt_(endsAt), capacityHours_(capacityHours)
{
    if (id_.empty() || endsAt_ < startsAt_) {
        throw TaskTransitionError("The sprint requires a valid ID and date range");
    }
    if (capacityHours_ < 0) {
        throw CapacityExceededError("Sprint capacity cannot be negative");
    }
}

const std::string& Sprint::id() const noexcept
{
    return id_;
}

const std::vector<std::shared_ptr<DevTask>>& Sprint::tasks() const noexcept
{
    return tasks_;
}

std::optional<std::chrono::sys_days> Sprint::completedAt() const noexcept
{
    return completedAt_;
}

Sprint::Forecast Sprint::forecastHours() const
{
    Forecast result{0.0, 0.0, capacityHours_};
    for (const auto& task : tasks_) {
        result.unallocatedHours -= task->estimatedHours();
        if (!wasComplete(*task, completedAt_)) {
            const auto difference = task->estimatedHours() - loggedHours(*task, completedAt_);
            result.remainingHours += std::max(difference, 0.0);
            result.overrunHours += std::max(-difference, 0.0);
        }
    }
    return result;
}

void Sprint::closeSprint(std::chrono::sys_days onDate, Backlog& backlog)
{
    if (completedAt_ || onDate < endsAt_) {
        throw TaskTransitionError("A sprint can be closed once, on or after its end date");
    }
    const auto laterActivity = [onDate](const auto& task) { return task->hasActivityAfter(onDate); };
    if (std::ranges::any_of(tasks_, laterActivity)) {
        throw TaskTransitionError("A sprint cannot be closed before activity on its scheduled tasks");
    }
    backlog.releaseTasks(tasks_);
    for (const auto& task : tasks_) {
        if (task->status() == TaskStatus::Done) {
            continue;
        }
        if (const auto assignee = task->assignee()) {
            assignee->releaseTask(task);
        }
        task->returnToBacklog();
    }
    completedAt_ = onDate;
}

} // namespace gamedev
