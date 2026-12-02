#pragma once

#include <chrono>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <string_view>

namespace gamedev {

class DevTask;
class GameStudio;
class Sprint;
class WorkLog;

enum class Skill {
    Programming,
    GameDesign,
    Art,
    Audio,
    QualityAssurance,
};

class TeamMember : public std::enable_shared_from_this<TeamMember> {
public:
    struct ProjectAllocation {
        std::string_view projectId;
        int weeklyHours;
    };

    TeamMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours);
    TeamMember(const TeamMember&) = delete;
    TeamMember& operator=(const TeamMember&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    int weeklyCapacityHours() const noexcept;
    bool hasSkill(Skill skill) const;

    std::int64_t freeHours(const ProjectAllocation& projectAllocation, std::chrono::sys_days week) const;
    void bookTask(
        const std::shared_ptr<DevTask>& task, const ProjectAllocation& projectAllocation, std::chrono::sys_days week);

private:
    friend class GameStudio;
    friend class Sprint;
    friend class WorkLog;

    using TaskReference = std::weak_ptr<DevTask>;

    std::int64_t peakCommittedHours(std::string_view projectId) const;
    void releaseTask(const std::shared_ptr<DevTask>& task) noexcept;

    std::string id_;
    std::string name_;
    std::set<Skill> skills_;
    int weeklyCapacityHours_;
    std::set<TaskReference, std::owner_less<>> committedTasks_;
};

} // namespace gamedev
