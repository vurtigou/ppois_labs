#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gamedev {

enum class EnemyKind;
class Encounter;
class EnemyArchetype;

// Учитывает места появления врагов и время, когда их можно использовать снова.
class SpawnPoint {
public:
    using Second = std::int64_t;

    // Задаёт расположение точки появления, тип врага, число мест и задержку их повторного использования.
    SpawnPoint(std::string id, double xMeters, double yMeters, EnemyKind enemyKind, int maxAlive, int cooldownSeconds);

    // Возвращает идентификатор точки появления.
    const std::string& id() const noexcept;
    // Возвращает координату по горизонтали в метрах.
    double xMeters() const noexcept;
    // Возвращает координату по вертикали в метрах.
    double yMeters() const noexcept;
    // Возвращает вид врагов, которым подходит точка появления.
    EnemyKind enemyKind() const noexcept;
    // Возвращает число врагов, которые могут одновременно занимать точку появления.
    int maxAlive() const noexcept;
    // Возвращает задержку в секундах до повторного использования освободившегося места.
    int cooldownSeconds() const noexcept;

    // Занимает места для группы врагов одного архетипа на заданное время с учётом задержки повторного появления.
    void reserveSpawns(const EnemyArchetype& archetype, int count, Second nowSeconds, Second occupiedSeconds);
    // Находит ближайшую секунду, когда в точке освободится запрошенное число мест.
    Second nextAvailableSecond(int count, Second nowSeconds) const;

private:
    friend class Encounter;
    friend class LevelZone;

    // Подсчитывает свободные места в точке появления на указанную секунду.
    int availableSlots(Second nowSeconds) const noexcept;
    // Очищает расписание занятых мест в точке появления.
    void resetReservations() noexcept;
    // Резервирует места и рассчитывает время их освобождения с учётом интервала между победами и задержки точки.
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
