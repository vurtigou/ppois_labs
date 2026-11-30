#pragma once

#include "DevTask.h"

#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class Backlog {
public:
    Backlog(std::string projectId, std::map<TaskPriority, int> priorityWeights);

    void registerTask(const std::shared_ptr<DevTask>& task);
    std::shared_ptr<DevTask> findTask(const std::string& taskId) const;

    std::vector<std::shared_ptr<DevTask>> rankReadyTasks(std::chrono::sys_days onDate) const;
    std::vector<std::shared_ptr<DevTask>> reserveTasks(const std::vector<std::string>& taskIds, int capacityHours);
    void releaseTasks(const std::vector<std::shared_ptr<DevTask>>& tasks);

private:
    bool isRegistered(const DevTask& task) const;
    bool isReady(const DevTask& task, std::chrono::sys_days onDate) const;
    int weightFor(TaskPriority priority) const;
    std::shared_ptr<DevTask> collectForReservation(const std::string& taskId, std::set<std::string>& requested) const;
    void validatePrerequisites(const DevTask& task, const std::set<std::string>& requestedIds) const;

    std::string projectId_;
    std::map<std::string, std::shared_ptr<DevTask>> tasks_;
    std::set<std::string> reservedTaskIds_;
    std::map<TaskPriority, int> priorityWeights_;
};

} // namespace gamedev
