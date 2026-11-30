#pragma once

#include "QuestObjective.h"
#include "RewardTable.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class Quest {
public:
    Quest(std::string id, std::string title, RewardTable reward, bool requiredForCampaign);

    const std::string& id() const noexcept;
    const std::string& title() const noexcept;
    const std::map<std::string, QuestObjective>& objectives() const noexcept;
    const RewardTable& reward() const noexcept;
    bool rewardClaimed() const noexcept;
    bool requiredForCampaign() const noexcept;

    void registerObjective(QuestObjective objective);
    std::vector<std::string> orderObjectives() const;
    bool applyProgress(EventType eventType, const LevelZone& zone, int amount);
    RewardTable::Quantities claimRewards(std::uint64_t seed);

private:
    std::set<std::string> completedObjectives() const;
    bool completed() const;

    std::string id_;
    std::string title_;
    std::map<std::string, QuestObjective> objectives_;
    RewardTable reward_;
    bool rewardClaimed_{false};
    bool requiredForCampaign_;
};

} // namespace gamedev
