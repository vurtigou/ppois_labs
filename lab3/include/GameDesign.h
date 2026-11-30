#pragma once

#include "GameLevel.h"
#include "Quest.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class GameDesign {
public:
    explicit GameDesign(std::string projectId);
    GameDesign(const GameDesign&) = delete;
    GameDesign& operator=(const GameDesign&) = delete;

    const std::string& projectId() const noexcept;
    int version() const noexcept;
    const std::map<std::string, GameLevel>& levels() const noexcept;
    const std::map<std::string, Quest>& quests() const noexcept;
    const std::optional<std::string>& startingLevelId() const noexcept;
    const std::vector<std::string>& levelOrder() const noexcept;
    const std::set<std::string>& designFlags() const noexcept;

    GameLevel& registerLevel(GameLevel&& level);
    const Quest& registerQuest(Quest quest);
    void setStartingLevel(std::string levelId);
    void setLevelOrder(std::vector<std::string> order);
    void setDesignFlags(std::set<std::string> flags);
    void advanceVersion();

    void validatePlayableDesign() const;
    double estimateCampaignMinutes(double difficulty, double playerDamagePerSecond) const;

private:
    void validateLevelOrder() const;
    void validateQuestZones() const;

    std::string projectId_;
    int version_{1};
    std::map<std::string, GameLevel> levels_;
    std::map<std::string, Quest> quests_;
    std::optional<std::string> startingLevelId_;
    std::vector<std::string> levelOrder_;
    std::set<std::string> designFlags_;
};

} // namespace gamedev
