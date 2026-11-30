#include "EnemyArchetype.h"

#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace gamedev {
namespace {

int scaledStat(int base, double multiplier, int minimum)
{
    if (base == 0) {
        return minimum;
    }
    const auto value = std::round(base * multiplier);
    if (!std::isfinite(value) || value > std::numeric_limits<int>::max()) {
        throw SpawnCapacityError("The scaled enemy stat exceeds the supported range");
    }
    return std::max(static_cast<int>(value), minimum);
}

} // namespace

EnemyArchetype::EnemyArchetype(
    std::string id, std::string name, EnemyKind kind, int health, int contactDamage, double scalingFactor)
    : id_(std::move(id)),
      name_(std::move(name)),
      kind_(kind),
      health_(health),
      contactDamage_(contactDamage),
      scalingFactor_(scalingFactor)
{
    if (id_.empty() || name_.empty() || health_ <= 0 || contactDamage_ < 0 ||
        !std::isfinite(scalingFactor_) || scalingFactor_ < 0.0) {
        throw SpawnCapacityError("An enemy archetype requires valid identity, base stats and scaling");
    }
}

const std::string& EnemyArchetype::id() const noexcept { return id_; }

const std::string& EnemyArchetype::name() const noexcept { return name_; }

EnemyKind EnemyArchetype::kind() const noexcept { return kind_; }

int EnemyArchetype::health() const noexcept { return health_; }

int EnemyArchetype::contactDamage() const noexcept { return contactDamage_; }

double EnemyArchetype::scalingFactor() const noexcept { return scalingFactor_; }

EnemyArchetype::Stats EnemyArchetype::statsAtDifficulty(double difficulty) const
{
    if (!std::isfinite(difficulty) || difficulty <= 0.0) {
        throw SpawnCapacityError("Difficulty must be finite and positive");
    }
    constexpr double baseDifficulty = 1.0;
    const auto multiplier = std::max(0.0, 1.0 + scalingFactor_ * (difficulty - baseDifficulty));
    return {scaledStat(health_, multiplier, 1), scaledStat(contactDamage_, multiplier, 0)};
}

double EnemyArchetype::estimateDefeatSeconds(double playerDamagePerSecond, double difficulty) const
{
    if (!std::isfinite(playerDamagePerSecond) || playerDamagePerSecond <= 0.0) {
        throw SpawnCapacityError("Player damage per second must be finite and positive");
    }
    const auto seconds = statsAtDifficulty(difficulty).health / playerDamagePerSecond;
    if (!std::isfinite(seconds)) {
        throw SpawnCapacityError("The time required to defeat the enemy exceeds the supported range");
    }
    return seconds;
}

} // namespace gamedev
