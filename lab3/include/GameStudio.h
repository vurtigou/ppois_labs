#pragma once

#include "GameProject.h"
#include "TeamMember.h"

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace gamedev {

class GameStudio {
public:
    struct WeeklyCapacity {
        int allocatedHours;
        int freeHours;
    };

    GameStudio(std::string id, std::string name);
    GameStudio(const GameStudio&) = delete;
    GameStudio& operator=(const GameStudio&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    TeamMember& registerMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours);

    GameProject& openProject(std::string projectId, std::string name, const GameProject::Limits& projectLimits);
    void allocateMember(GameProject& project, TeamMember& member, int weeklyHours);
    std::map<std::string, WeeklyCapacity> weeklyCapacityReport() const;
    void rebalanceAllocations(TeamMember& member, const std::map<std::string, int>& hoursByProject);

private:
    const std::shared_ptr<TeamMember>& registeredMember(const TeamMember& member) const;
    std::int64_t allocatedHours(const std::shared_ptr<TeamMember>& member) const;
    void validateRebalance(const TeamMember& member, const std::map<std::string, int>& hoursByProject) const;

    std::string id_;
    std::string name_;
    std::map<std::string, std::shared_ptr<TeamMember>> members_;
    std::map<std::string, std::unique_ptr<GameProject>> projects_;
};

} // namespace gamedev
