#pragma once

#include "QuestObjective.h"
#include "RewardTable.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

// Хранит цели задания игрока и выдаёт награду после выполнения всех целей.
class Quest {
public:
    // Создаёт квест с таблицей наград и признаком обязательности для кампании.
    Quest(std::string id, std::string title, RewardTable reward, bool requiredForCampaign);

    // Возвращает идентификатор квеста.
    const std::string& id() const noexcept;
    // Возвращает заголовок квеста.
    const std::string& title() const noexcept;
    // Возвращает цели квеста по их идентификаторам.
    const std::map<std::string, QuestObjective>& objectives() const noexcept;
    // Возвращает таблицу наград квеста.
    const RewardTable& reward() const noexcept;
    // Показывает, была ли уже выдана награда за квест.
    bool rewardClaimed() const noexcept;
    // Показывает, требуется ли завершить квест для прохождения кампании.
    bool requiredForCampaign() const noexcept;

    // Добавляет в квест цель с уникальным идентификатором до выдачи награды.
    void registerObjective(QuestObjective objective);
    // Упорядочивает цели по зависимостям и выявляет циклы и неизвестные цели-предшественники.
    std::vector<std::string> orderObjectives() const;
    // Засчитывает событие доступным целям и сообщает, завершился ли квест при его обработке.
    bool applyProgress(EventType eventType, const LevelZone& zone, int amount);
    // Выдаёт награды за выполненный квест и отмечает, что их уже забрали.
    RewardTable::Quantities claimRewards(std::uint64_t seed);

private:
    // Собирает идентификаторы целей, для которых набрано требуемое число событий.
    std::set<std::string> completedObjectives() const;
    // Проверяет, есть ли в квесте цели и выполнены ли они все.
    bool completed() const;

    std::string id_;
    std::string title_;
    std::map<std::string, QuestObjective> objectives_;
    RewardTable reward_;
    bool rewardClaimed_{false};
    bool requiredForCampaign_;
};

} // namespace gamedev
