#include "GameStudio.h"

#include "exceptions.h"

#include <utility>
#include <vector>

namespace gamedev {
namespace {

template <typename Key, typename Compare>
int hoursFor(const std::map<Key, int, Compare>& allocations, const Key& key)
{
    const auto position = allocations.find(key);
    return position == allocations.end() ? 0 : position->second;
}

template <typename Key, typename Compare>
void setHours(std::map<Key, int, Compare>& allocations, const Key& key, int hours)
{
    if (hours == 0) {
        allocations.erase(key);
    } else {
        allocations.insert_or_assign(key, hours);
    }
}

} // namespace

GameStudio::GameStudio(std::string id, std::string name) : id_(std::move(id)), name_(std::move(name))
{
    if (id_.empty() || name_.empty()) {
        throw ProjectConflictError("A studio requires an ID and name");
    }
}

const std::string& GameStudio::id() const noexcept
{
    return id_;
}

const std::string& GameStudio::name() const noexcept
{
    return name_;
}

TeamMember& GameStudio::registerMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours)
{
    if (members_.contains(id)) {
        throw ProjectConflictError("The studio already has a member with this ID");
    }
    auto member = std::make_shared<TeamMember>(id, std::move(name), std::move(skills), weeklyCapacityHours);
    const auto position = members_.emplace(std::move(id), std::move(member)).first;
    return *position->second;
}

GameProject& GameStudio::openProject(std::string projectId, std::string name, const GameProject::Limits& projectLimits)
{
    if (projects_.contains(projectId)) {
        throw ProjectConflictError("The studio already has a project with this ID");
    }
    auto project = std::make_unique<GameProject>(projectId, std::move(name), projectLimits);
    const auto position = projects_.emplace(std::move(projectId), std::move(project)).first;
    return *position->second;
}

void GameStudio::allocateMember(GameProject& project, TeamMember& member, int weeklyHours)
{
    const auto& registered = registeredMember(member);
    const auto found = projects_.find(project.id());
    if (found == projects_.end() || found->second.get() != &project) {
        throw ProjectConflictError("The project does not belong to this studio");
    }

    auto& allocations = project.team().allocations_;
    const auto total = allocatedHours(registered) - hoursFor(allocations, registered) + weeklyHours;
    if (weeklyHours < 0 || total > member.weeklyCapacityHours() || member.peakCommittedHours(project.id()) > weeklyHours) {
        throw CapacityExceededError("The allocation exceeds capacity or leaves active tasks without enough hours");
    }
    setHours(allocations, registered, weeklyHours);
}

std::map<std::string, GameStudio::WeeklyCapacity> GameStudio::weeklyCapacityReport() const
{
    std::map<std::string, WeeklyCapacity> report;
    for (const auto& [id, member] : members_) {
        const auto allocated = static_cast<int>(allocatedHours(member));
        report.emplace(id, WeeklyCapacity{allocated, member->weeklyCapacityHours() - allocated});
    }
    return report;
}

void GameStudio::rebalanceAllocations(TeamMember& member, const std::map<std::string, int>& hoursByProject)
{
    const auto& registered = registeredMember(member);
    validateRebalance(member, hoursByProject);

    using Allocations = DevelopmentTeam::Allocations;
    std::vector<std::pair<Allocations*, Allocations>> changes;
    for (const auto& [projectId, project] : projects_) {
        auto& current = project->team().allocations_;
        const auto proposed = hoursFor(hoursByProject, projectId);
        if (hoursFor(current, registered) != proposed) {
            changes.emplace_back(&current, current);
            setHours(changes.back().second, registered, proposed);
        }
    }
    for (auto& [current, proposed] : changes) {
        current->swap(proposed);
    }
}

const std::shared_ptr<TeamMember>& GameStudio::registeredMember(const TeamMember& member) const
{
    const auto found = members_.find(member.id());
    if (found == members_.end() || found->second.get() != &member) {
        throw ProjectConflictError("The member does not belong to this studio");
    }
    return found->second;
}

std::int64_t GameStudio::allocatedHours(const std::shared_ptr<TeamMember>& member) const
{
    std::int64_t total = 0;
    for (const auto& entry : projects_) {
        total += hoursFor(entry.second->team().allocations_, member);
    }
    return total;
}

void GameStudio::validateRebalance(const TeamMember& member, const std::map<std::string, int>& hoursByProject) const
{
    std::int64_t total = 0;
    for (const auto& [projectId, hours] : hoursByProject) {
        if (!projects_.contains(projectId)) {
            throw ProjectConflictError("The allocation names an unknown project");
        }
        if (hours < 0) {
            throw CapacityExceededError("Allocated hours cannot be negative");
        }
        total += hours;
    }
    if (total > member.weeklyCapacityHours()) {
        throw CapacityExceededError("The proposed total exceeds the member's weekly capacity");
    }
    for (const auto& entry : projects_) {
        if (member.peakCommittedHours(entry.first) > hoursFor(hoursByProject, entry.first)) {
            throw CapacityExceededError("A project allocation would no longer cover its active tasks");
        }
    }
}

} // namespace gamedev
