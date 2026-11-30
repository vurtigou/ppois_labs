#pragma once

#include "TaskDependency.h"
#include "WorkLog.h"

#include <chrono>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class DevelopmentTeam;
class Sprint;
class TeamMember;
enum class Skill;

enum class TaskPriority {
    Low,
    Normal,
    High,
    Urgent,
};

enum class TaskStatus {
    Ready,
    Assigned,
    InProgress,
    Done,
};

class DevTask : public std::enable_shared_from_this<DevTask> {
public:
    DevTask(std::string id,
            std::string projectId,
            std::string title,
            TaskPriority priority,
            Skill requiredSkill,
            int estimatedHours,
            std::chrono::sys_days dueDate);
    DevTask(const DevTask&) = delete;
    DevTask& operator=(const DevTask&) = delete;

    const std::string& id() const noexcept;
    const std::string& projectId() const noexcept;
    TaskPriority priority() const noexcept;
    Skill requiredSkill() const noexcept;
    int estimatedHours() const noexcept;
    std::chrono::sys_days dueDate() const noexcept;
    std::optional<std::chrono::sys_days> plannedWeek() const noexcept;
    TaskStatus status() const noexcept;
    std::optional<std::chrono::sys_days> completedOn() const noexcept;
    std::shared_ptr<TeamMember> assignee() const noexcept;
    const std::set<std::string>& reviewerIds() const noexcept;
    const std::vector<TaskDependency>& dependencies() const noexcept;
    const std::vector<WorkLog>& workLogs() const noexcept;

    void addPrerequisite(const std::shared_ptr<const DevTask>& prerequisite, int lagDays);
    void startWork(std::chrono::sys_days onDate);
    void completeTask(const std::set<std::string>& approvals, std::chrono::sys_days onDate);

private:
    friend class DevelopmentTeam;
    friend class Sprint;
    friend class TeamMember;
    friend class WorkLog;

    void checkStartConditions(std::chrono::sys_days onDate) const;
    bool hasActivityAfter(std::chrono::sys_days onDate) const;
    void assignTo(const std::shared_ptr<TeamMember>& member, std::chrono::sys_days week);
    void setReviewerIds(std::set<std::string> reviewerIds) noexcept;
    void returnToBacklog() noexcept;

    std::string id_;
    std::string projectId_;
    std::string title_;
    TaskPriority priority_;
    Skill requiredSkill_;
    int estimatedHours_;
    std::chrono::sys_days dueDate_;
    std::optional<std::chrono::sys_days> plannedWeek_;
    TaskStatus status_{TaskStatus::Ready};
    std::optional<std::chrono::sys_days> startedOn_;
    std::optional<std::chrono::sys_days> completedOn_;
    std::weak_ptr<TeamMember> assignee_;
    // For an assigned task, nullopt means mandatory reviewers have yet to be selected.
    std::optional<std::set<std::string>> reviewerIds_;
    std::vector<TaskDependency> dependencies_;
    std::vector<WorkLog> workLogs_;
};

} // namespace gamedev
