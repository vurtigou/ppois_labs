#include "TaskDependency.h"

#include "DevTask.h"
#include "exceptions.h"

#include <utility>

namespace gamedev {

TaskDependency::TaskDependency(
    std::shared_ptr<const DevTask> predecessor, const std::shared_ptr<const DevTask>& successor, int lagDays)
    : predecessor_(std::move(predecessor)), successor_(successor), lagDays_(lagDays)
{
    if (!predecessor_ || !successor || predecessor_->projectId() != successor->projectId()) {
        throw ProjectConflictError("A dependency requires two tasks from the same project");
    }
    if (predecessor_->id() == successor->id()) {
        throw DependencyCycleError("A task cannot precede itself");
    }
    if (lagDays_ < 0) {
        throw TaskTransitionError("A dependency lag cannot be negative");
    }
}

const std::shared_ptr<const DevTask>& TaskDependency::predecessor() const noexcept
{
    return predecessor_;
}

std::shared_ptr<const DevTask> TaskDependency::successor() const noexcept
{
    return successor_.lock();
}

int TaskDependency::lagDays() const noexcept
{
    return lagDays_;
}

std::chrono::sys_days TaskDependency::earliestStart(std::chrono::sys_days finishForecast) const noexcept
{
    return finishForecast + std::chrono::days{lagDays_};
}

bool TaskDependency::blocksStart(std::chrono::sys_days onDate) const noexcept
{
    const auto completedOn = predecessor_->completedOn();
    return predecessor_->status() != TaskStatus::Done || !completedOn || onDate < earliestStart(*completedOn);
}

} // namespace gamedev
