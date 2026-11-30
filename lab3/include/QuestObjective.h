#pragma once

#include <memory>
#include <set>
#include <string>

namespace gamedev {

class LevelZone;

enum class EventType {
    EnterZone,
    DefeatEnemy,
    CollectItem,
    Interact,
};

class QuestObjective {
public:
    struct Remaining {
        int count;
        bool blocked;
    };

    QuestObjective(std::string id,
                   EventType eventType,
                   std::shared_ptr<const LevelZone> zone,
                   int requiredCount,
                   std::set<std::string> prerequisiteIds = {});

    const std::string& id() const noexcept;
    EventType eventType() const noexcept;
    const LevelZone& zone() const noexcept;
    int requiredCount() const noexcept;
    int progressCount() const noexcept;
    const std::set<std::string>& prerequisiteIds() const noexcept;

    int acceptEvent(EventType eventType, const LevelZone& zone, int amount);
    Remaining remainingEvents(const std::set<std::string>& completedIds) const;

private:
    std::string id_;
    EventType eventType_;
    std::shared_ptr<const LevelZone> zone_;
    int requiredCount_;
    int progressCount_{0};
    std::set<std::string> prerequisiteIds_;
};

} // namespace gamedev
