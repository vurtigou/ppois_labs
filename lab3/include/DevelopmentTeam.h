#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class DevTask;
class GameStudio;
class TeamMember;

class DevelopmentTeam {
public:
    DevelopmentTeam(std::string id, std::string name, std::size_t minimumReviewers);
    DevelopmentTeam(const DevelopmentTeam&) = delete;
    DevelopmentTeam& operator=(const DevelopmentTeam&) = delete;

    std::shared_ptr<TeamMember> assignTask(const std::shared_ptr<DevTask>& task, std::chrono::sys_days week);
    std::vector<std::shared_ptr<TeamMember>> chooseReviewers(DevTask& task, std::chrono::sys_days week) const;

    std::int64_t weeklyCapacity() const noexcept;

private:
    friend class GameStudio;

    using Allocations = std::map<std::shared_ptr<TeamMember>, int, std::owner_less<>>;

    std::string id_;
    std::string name_;
    Allocations allocations_;
    std::size_t minimumReviewers_;
};

} // namespace gamedev
