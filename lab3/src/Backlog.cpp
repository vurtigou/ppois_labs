#include "Backlog.h"

#include "exceptions.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace gamedev {

Backlog::Backlog(std::string projectId, std::map<TaskPriority, int> priorityWeights)
    : projectId_(std::move(projectId)), priorityWeights_(std::move(priorityWeights))
{
    if (projectId_.empty()) {
        throw ProjectConflictError("A backlog requires a project ID");
    }
}

void Backlog::registerTask(const std::shared_ptr<DevTask>& task)
{
    if (!task || task->projectId() != projectId_ || !tasks_.try_emplace(task->id(), task).second) {
        throw ProjectConflictError("The backlog requires a task from its own project with a unique ID");
    }
}

std::shared_ptr<DevTask> Backlog::findTask(const std::string& taskId) const
{
    const auto position = tasks_.find(taskId);
    return position == tasks_.end() ? nullptr : position->second;
}

std::vector<std::shared_ptr<DevTask>> Backlog::rankReadyTasks(std::chrono::sys_days onDate) const
{
    std::vector<std::shared_ptr<DevTask>> ready;
    for (const auto& entry : tasks_) {
        if (isReady(*entry.second, onDate)) {
            ready.push_back(entry.second);
        }
    }
    std::ranges::sort(ready, [this](const auto& left, const auto& right) {
        const auto leftWeight = weightFor(left->priority());
        const auto rightWeight = weightFor(right->priority());
        if (leftWeight != rightWeight) {
            return leftWeight > rightWeight;
        }
        if (left->dueDate() != right->dueDate()) {
            return left->dueDate() < right->dueDate();
        }
        return left->id() < right->id();
    });
    return ready;
}

std::vector<std::shared_ptr<DevTask>> Backlog::reserveTasks(const std::vector<std::string>& taskIds, int capacityHours)
{
    if (capacityHours < 0) {
        throw CapacityExceededError("Sprint capacity cannot be negative");
    }

    std::int64_t remaining = capacityHours;
    std::set<std::string> requested;
    std::vector<std::shared_ptr<DevTask>> result;
    result.reserve(taskIds.size());
    for (const auto& id : taskIds) {
        auto task = collectForReservation(id, requested);
        remaining -= task->estimatedHours();
        if (remaining < 0) {
            throw CapacityExceededError("The selected task estimates exceed sprint capacity");
        }
        result.push_back(std::move(task));
    }
    for (const auto& task : result) {
        validatePrerequisites(*task, requested);
    }

    reservedTaskIds_.merge(requested);
    return result;
}

void Backlog::releaseTasks(const std::vector<std::shared_ptr<DevTask>>& tasks)
{
    for (const auto& task : tasks) {
        if (!task || !isRegistered(*task) || !reservedTaskIds_.contains(task->id())) {
            throw ProjectConflictError("All released tasks must be reserved in this backlog");
        }
    }
    for (const auto& task : tasks) {
        reservedTaskIds_.erase(task->id());
    }
}

bool Backlog::isRegistered(const DevTask& task) const
{
    return findTask(task.id()).get() == &task;
}

bool Backlog::isReady(const DevTask& task, std::chrono::sys_days onDate) const
{
    if (task.status() != TaskStatus::Ready || reservedTaskIds_.contains(task.id())) {
        return false;
    }
    return std::ranges::all_of(task.dependencies(), [&](const TaskDependency& dependency) {
        return isRegistered(*dependency.predecessor()) && !dependency.blocksStart(onDate);
    });
}

int Backlog::weightFor(TaskPriority priority) const
{
    const auto entry = priorityWeights_.find(priority);
    return entry == priorityWeights_.end() ? 0 : entry->second;
}

std::shared_ptr<DevTask> Backlog::collectForReservation(const std::string& taskId, std::set<std::string>& requested) const
{
    auto task = findTask(taskId);
    if (!task || !requested.insert(taskId).second) {
        throw ProjectConflictError("The sprint request contains an unknown or repeated task");
    }
    if (reservedTaskIds_.contains(taskId) || (task->status() != TaskStatus::Ready && task->status() != TaskStatus::Assigned)) {
        throw TaskTransitionError("The sprint requires available tasks that have not started");
    }
    return task;
}

void Backlog::validatePrerequisites(const DevTask& task, const std::set<std::string>& requestedIds) const
{
    for (const auto& dependency : task.dependencies()) {
        const auto& predecessor = *dependency.predecessor();
        if (!isRegistered(predecessor)) {
            throw ProjectConflictError("The prerequisite is not registered in this project's backlog");
        }
        if (predecessor.status() != TaskStatus::Done && !requestedIds.contains(predecessor.id())) {
            throw TaskTransitionError("An unfinished prerequisite must be planned in the same sprint");
        }
    }
}

} // namespace gamedev
