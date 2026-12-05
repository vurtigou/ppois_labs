#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace gamedev {

// Хранит гарантированные награды и выбирает случайную награду по весам.
class RewardTable {
public:
    using Quantities = std::map<std::string, int>;

    // Задаёт количества наград, веса случайного выбора и список гарантированных наград.
    RewardTable(std::string id,
                std::map<std::string, int> weights,
                Quantities quantities,
                std::set<std::string> guaranteedRewardIds = {});

    // Возвращает идентификатор таблицы наград.
    const std::string& id() const noexcept;
    // Возвращает веса наград для случайного выбора.
    const std::map<std::string, int>& weights() const noexcept;
    // Возвращает количество предметов для каждой награды.
    const Quantities& quantities() const noexcept;
    // Возвращает идентификаторы наград, которые выдаются гарантированно.
    const std::set<std::string>& guaranteedRewardIds() const noexcept;

    // Собирает гарантированные награды и при положительных весах добавляет одну случайную.
    Quantities rollRewards(std::uint64_t seed) const;
    // Вычисляет ожидаемое количество указанной награды за одну выдачу.
    double expectedQuantity(const std::string& rewardId) const;

private:
    // Суммирует веса случайных наград с проверкой на переполнение.
    std::uint64_t totalWeight() const;
    // Проверяет идентификаторы наград и согласованность их весов, количеств и гарантий.
    void validate() const;

    std::string id_;
    std::map<std::string, int> weights_;
    Quantities quantities_;
    std::set<std::string> guaranteedRewardIds_;
};

} // namespace gamedev
