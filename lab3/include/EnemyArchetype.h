#pragma once

#include <string>

namespace gamedev {

enum class EnemyKind {
    Melee,
    Ranged,
    Flying,
    Boss,
};

class EnemyArchetype {
public:
    struct Stats {
        int health;
        int contactDamage;
    };

    EnemyArchetype(std::string id, std::string name, EnemyKind kind, int health, int contactDamage, double scalingFactor);

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    EnemyKind kind() const noexcept;
    int health() const noexcept;
    int contactDamage() const noexcept;
    double scalingFactor() const noexcept;

    Stats statsAtDifficulty(double difficulty) const;
    double estimateDefeatSeconds(double playerDamagePerSecond, double difficulty) const;

private:
    std::string id_;
    std::string name_;
    EnemyKind kind_;
    int health_;
    int contactDamage_;
    double scalingFactor_;
};

} // namespace gamedev
