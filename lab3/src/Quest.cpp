#include "Quest.h"

#include "exceptions.h"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace gamedev {
namespace {

using Incoming = std::map<std::string, std::size_t>;
using Dependents = std::map<std::string, std::vector<std::string>>;

Dependents linkObjectives(const std::map<std::string, QuestObjective>& objectives, Incoming& incoming)
{
    Dependents dependents;
    for (const auto& [id, objective] : objectives) {
        incoming.emplace(id, objective.prerequisiteIds().size());
        for (const auto& prerequisite : objective.prerequisiteIds()) {
            if (!objectives.contains(prerequisite)) {
                throw QuestRewardError("Unknown prerequisite objective " + prerequisite + " for " + id);
            }
            dependents[prerequisite].push_back(id);
        }
    }
    return dependents;
}

bool isComplete(const QuestObjective& objective)
{
    return objective.progressCount() == objective.requiredCount();
}

} // namespace

Quest::Quest(std::string id, std::string title, RewardTable reward, bool requiredForCampaign)
    : id_(std::move(id)), title_(std::move(title)), reward_(std::move(reward)), requiredForCampaign_(requiredForCampaign)
{
    if (id_.empty() || title_.empty()) {
        throw QuestRewardError("A quest requires an ID and title");
    }
}

const std::string& Quest::id() const noexcept { return id_; }

const std::string& Quest::title() const noexcept { return title_; }

const std::map<std::string, QuestObjective>& Quest::objectives() const noexcept { return objectives_; }

const RewardTable& Quest::reward() const noexcept { return reward_; }

bool Quest::rewardClaimed() const noexcept { return rewardClaimed_; }

bool Quest::requiredForCampaign() const noexcept { return requiredForCampaign_; }

void Quest::registerObjective(QuestObjective objective)
{
    if (rewardClaimed_) {
        throw QuestRewardError("Objectives cannot be added after a quest reward was claimed");
    }
    const auto id = objective.id();
    if (!objectives_.try_emplace(id, std::move(objective)).second) {
        throw QuestRewardError("This quest already has an objective with that ID");
    }
}

std::vector<std::string> Quest::orderObjectives() const
{
    Incoming incoming;
    const auto dependents = linkObjectives(objectives_, incoming);
    std::set<std::string> ready;
    for (const auto& [id, count] : incoming) {
        if (count == 0) {
            ready.insert(id);
        }
    }

    std::vector<std::string> order;
    while (!ready.empty()) {
        const auto next = ready.extract(ready.begin());
        order.push_back(next.value());
        const auto outgoing = dependents.find(next.value());
        if (outgoing != dependents.end()) {
            for (const auto& id : outgoing->second) {
                if (--incoming.at(id) == 0) {
                    ready.insert(id);
                }
            }
        }
    }
    if (order.size() != objectives_.size()) {
        throw DependencyCycleError("The quest objective prerequisites contain a cycle: " + id_);
    }
    return order;
}

bool Quest::applyProgress(EventType eventType, const LevelZone& zone, int amount)
{
    if (amount < 0) {
        throw QuestRewardError("Quest progress cannot be negative");
    }
    const auto order = orderObjectives();
    const auto completedBeforeEvent = completedObjectives();
    if (completedBeforeEvent.size() == objectives_.size()) {
        return false;
    }
    for (const auto& id : order) {
        auto& objective = objectives_.at(id);
        if (!objective.remainingEvents(completedBeforeEvent).blocked) {
            objective.acceptEvent(eventType, zone, amount);
        }
    }
    return completed();
}

RewardTable::Quantities Quest::claimRewards(std::uint64_t seed)
{
    orderObjectives();
    if (rewardClaimed_ || !completed()) {
        throw QuestRewardError("Quest rewards can be claimed once, after completing all objectives");
    }
    auto rewards = reward_.rollRewards(seed);
    rewardClaimed_ = true;
    return rewards;
}

std::set<std::string> Quest::completedObjectives() const
{
    std::set<std::string> done;
    for (const auto& [id, objective] : objectives_) {
        if (isComplete(objective)) {
            done.insert(id);
        }
    }
    return done;
}

bool Quest::completed() const
{
    return !objectives_.empty() && std::ranges::all_of(objectives_, [](const auto& item) { return isComplete(item.second); });
}

} // namespace gamedev
