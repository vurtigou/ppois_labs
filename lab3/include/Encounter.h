#pragma once

#include "SpawnPoint.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class EnemyArchetype;
class LevelZone;

// Задаёт состав боя и распределяет врагов по точкам появления с учётом ограничений.
class Encounter {
public:
    using EnemyCounts = std::map<std::shared_ptr<const EnemyArchetype>, int, std::owner_less<>>;

    struct SpawnBatch {
        std::string spawnPointId;
        std::string archetypeId;
        int count;
        SpawnPoint::Second startSecond;
        SpawnPoint::Second lastDefeatSecond;
    };

    // Задаёт состав боя, лимиты времени и угрозы и правила появления врагов волнами.
    Encounter(std::string id, EnemyCounts enemyCounts, int timeLimitSeconds, int threatBudget, bool mandatory, bool singleWave);

    // Возвращает идентификатор боя.
    const std::string& id() const noexcept;
    // Возвращает количество врагов каждого архетипа в бою.
    const EnemyCounts& enemyCounts() const noexcept;
    // Возвращает лимит времени боя в секундах.
    int timeLimitSeconds() const noexcept;
    // Возвращает допустимую суммарную угрозу от врагов.
    int threatBudget() const noexcept;
    // Показывает, обязателен ли этот бой для прохождения.
    bool mandatory() const noexcept;
    // Показывает, должны ли все враги боя появиться одной волной.
    bool singleWave() const noexcept;

    // Строит расписание появления врагов в зоне для заданной сложности и планового урона игрока.
    std::vector<SpawnBatch> planWaves(const LevelZone& zone, double difficulty) const;
    // Складывает контактный урон врагов на заданной сложности и сравнивает его с лимитом боя.
    std::int64_t verifyThreatBudget(double difficulty) const;
    // Оценивает длительность боя в секундах до победы над последним врагом.
    double estimateDuration(const LevelZone& zone, double difficulty, double playerDamagePerSecond) const;

private:
    struct Group {
        const EnemyArchetype* enemy;
        int remaining;
        SpawnPoint::Second defeatSeconds;
    };

    // Готовит группы врагов для планировщика и рассчитывает время победы над врагом каждого архетипа.
    std::vector<Group> prepareGroups(double difficulty, double playerDamagePerSecond) const;
    // Распределяет врагов по точкам и времени появления с учётом вместимости и лимита времени боя.
    std::vector<SpawnBatch> scheduleWaves(const LevelZone& zone, double difficulty, double playerDamagePerSecond) const;
    // Размещает очередную часть группы в доступных точках и обновляет расписание боя.
    void scheduleGroup(Group& group,
                       std::vector<SpawnPoint>& points,
                       SpawnPoint::Second second,
                       SpawnPoint::Second& combatFinish,
                       std::vector<SpawnBatch>& batches) const;
    // Находит ближайший момент, когда для оставшихся врагов появится подходящее место.
    SpawnPoint::Second nextWaveSecond(const std::vector<Group>& groups,
                                     const std::vector<SpawnPoint>& points,
                                     SpawnPoint::Second second) const;

    std::string id_;
    EnemyCounts enemyCounts_;
    int timeLimitSeconds_;
    int threatBudget_;
    bool mandatory_;
    bool singleWave_;
};

} // namespace gamedev
