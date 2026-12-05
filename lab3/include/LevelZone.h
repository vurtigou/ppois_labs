#pragma once

#include "SpawnPoint.h"

#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class Encounter;

// Описывает область уровня с её размерами, боями и точками появления врагов.
class LevelZone {
public:
    // Создаёт зону уровня с указанными названием и размерами в метрах.
    LevelZone(std::string id, std::string name, double widthMeters, double heightMeters);

    // Копирует параметры зоны и точки появления, сохраняя ссылки на те же бои.
    LevelZone(const LevelZone& other);
    // Запрещает копирующее присваивание для зоны.
    LevelZone& operator=(const LevelZone&) = delete;

    // Возвращает идентификатор зоны.
    const std::string& id() const noexcept;
    // Возвращает название зоны.
    const std::string& name() const noexcept;
    // Возвращает ширину в метрах.
    double widthMeters() const noexcept;
    // Возвращает высоту в метрах.
    double heightMeters() const noexcept;
    // Возвращает точки появления врагов в зоне.
    const std::vector<SpawnPoint>& spawnPoints() const noexcept;
    // Возвращает бои, зарегистрированные в зоне.
    const std::vector<std::shared_ptr<const Encounter>>& encounters() const noexcept;

    // Добавляет в зону бой с уникальным идентификатором.
    void registerEncounter(std::shared_ptr<const Encounter> encounter);
    // Проверяет координаты и вместимость зоны, затем добавляет точку появления врагов.
    void placeSpawnPoint(SpawnPoint point);
    // Проверяет, хватит ли совместимых мест для всех врагов каждого одноволнового боя.
    void validateSpawnCapacity() const;

private:
    std::string id_;
    std::string name_;
    double widthMeters_;
    double heightMeters_;
    std::vector<SpawnPoint> spawnPoints_;
    std::vector<std::shared_ptr<const Encounter>> encounters_;
};

} // namespace gamedev
