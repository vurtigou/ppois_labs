#pragma once

#include <string>

namespace gamedev {

enum class EnemyKind {
    Melee,
    Ranged,
    Flying,
    Boss,
};

// Описывает тип врага и рассчитывает его здоровье и урон для выбранной сложности.
class EnemyArchetype {
public:
    struct Stats {
        int health;
        int contactDamage;
    };

    // Создаёт тип противника с базовым здоровьем, контактным уроном и коэффициентом роста сложности.
    EnemyArchetype(std::string id, std::string name, EnemyKind kind, int health, int contactDamage, double scalingFactor);

    // Возвращает идентификатор архетипа противника.
    const std::string& id() const noexcept;
    // Возвращает название архетипа противника.
    const std::string& name() const noexcept;
    // Возвращает вид противника.
    EnemyKind kind() const noexcept;
    // Возвращает базовое здоровье противника.
    int health() const noexcept;
    // Возвращает базовый урон при контакте с противником.
    int contactDamage() const noexcept;
    // Возвращает коэффициент роста характеристик со сложностью.
    double scalingFactor() const noexcept;

    // Рассчитывает здоровье и контактный урон противника для выбранной сложности.
    Stats statsAtDifficulty(double difficulty) const;
    // Оценивает время победы над противником по его здоровью и урону игрока в секунду.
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
