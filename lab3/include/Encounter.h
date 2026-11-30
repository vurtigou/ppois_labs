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

    Encounter(std::string id, EnemyCounts enemyCounts, int timeLimitSeconds, int threatBudget, bool mandatory, bool singleWave);

    const std::string& id() const noexcept;
    const EnemyCounts& enemyCounts() const noexcept;
    int timeLimitSeconds() const noexcept;
    int threatBudget() const noexcept;
    bool mandatory() const noexcept;
    bool singleWave() const noexcept;

    std::vector<SpawnBatch> planWaves(const LevelZone& zone, double difficulty) const;
    std::int64_t verifyThreatBudget(double difficulty) const;
    double estimateDuration(const LevelZone& zone, double difficulty, double playerDamagePerSecond) const;

private:
    struct Group {
        const EnemyArchetype* enemy;
        int remaining;
        SpawnPoint::Second defeatSeconds;
    };

    std::vector<Group> prepareGroups(double difficulty, double playerDamagePerSecond) const;
    std::vector<SpawnBatch> scheduleWaves(const LevelZone& zone, double difficulty, double playerDamagePerSecond) const;
    void scheduleGroup(Group& group,
                       std::vector<SpawnPoint>& points,
                       SpawnPoint::Second second,
                       SpawnPoint::Second& combatFinish,
                       std::vector<SpawnBatch>& batches) const;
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
