#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

class DevTask;
class TeamMember;

class WorkLog {
public:
    WorkLog(std::string id,
            const std::shared_ptr<TeamMember>& member,
            const std::shared_ptr<DevTask>& task,
            std::chrono::sys_seconds startedAt,
            std::chrono::sys_seconds finishedAt);

    void postWork() const;
    std::map<std::chrono::sys_days, double> splitHoursByDay() const;

private:
    friend class DevTask;
    friend class TeamMember;

    void validateInterval() const;
    std::chrono::sys_days lastWorkedDay() const noexcept;
    bool overlaps(const WorkLog& other) const noexcept;
    void validateMemberHistory(const TeamMember& member) const;

    std::string id_;
    std::weak_ptr<TeamMember> member_;
    std::weak_ptr<DevTask> task_;
    std::chrono::sys_seconds startedAt_;
    std::chrono::sys_seconds finishedAt_;
};

} // namespace gamedev
