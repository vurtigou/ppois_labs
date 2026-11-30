#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gamedev {

enum class EnemyKind;
class Encounter;
class EnemyArchetype;

class SpawnPoint {
public:
    using Second = std::int64_t;

    SpawnPoint(std::string id, double xMeters, double yMeters, EnemyKind enemyKind, int maxAlive, int cooldownSeconds);

    const std::string& id() const noexcept;
    double xMeters() const noexcept;
    double yMeters() const noexcept;
    EnemyKind enemyKind() const noexcept;
    int maxAlive() const noexcept;
    int cooldownSeconds() const noexcept;

    void reserveSpawns(const EnemyArchetype& archetype, int count, Second nowSeconds, Second occupiedSeconds);
    Second nextAvailableSecond(int count, Second nowSeconds) const;

private:
    friend class Encounter;
    friend class LevelZone;

    int availableSlots(Second nowSeconds) const noexcept;
    void resetReservations() noexcept;
    void reserveSlots(const EnemyArchetype& archetype, int count, Second now, Second firstDefeat, Second interval);

    std::string id_;
    double xMeters_;
    double yMeters_;
    EnemyKind enemyKind_;
    int maxAlive_;
    int cooldownSeconds_;
    std::vector<Second> occupiedUntil_;
    Second lastReservationSecond_{};
};

} // namespace gamedev
