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

// Засчитывает нужное число подходящих игровых событий в заданной зоне.
class QuestObjective {
public:
    struct Remaining {
        int count;
        bool blocked;
    };

    // Задаёт тип события, зону, нужное число повторений и предшествующие цели.
    QuestObjective(std::string id,
                   EventType eventType,
                   std::shared_ptr<const LevelZone> zone,
                   int requiredCount,
                   std::set<std::string> prerequisiteIds = {});

    // Возвращает идентификатор цели квеста.
    const std::string& id() const noexcept;
    // Возвращает тип события, которое засчитывается для цели.
    EventType eventType() const noexcept;
    // Возвращает зону, в которой засчитываются события.
    const LevelZone& zone() const noexcept;
    // Возвращает число событий, необходимое для выполнения цели.
    int requiredCount() const noexcept;
    // Возвращает число уже засчитанных событий.
    int progressCount() const noexcept;
    // Возвращает идентификаторы целей, которые нужно выполнить раньше.
    const std::set<std::string>& prerequisiteIds() const noexcept;

    // Засчитывает подходящие по типу и зоне события в пределах цели и возвращает фактический прирост.
    int acceptEvent(EventType eventType, const LevelZone& zone, int amount);
    // Возвращает число недостающих событий и показывает, заблокирована ли цель её предшественниками.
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
