#pragma once

#include "ZoneConnection.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class LevelZone;
class Scene;

// Хранит сцену, зоны и переходы уровня и находит самый быстрый путь между зонами.
class GameLevel {
public:
    struct Route {
        std::vector<std::string> zoneIds;
        double travelMinutes;
    };

    // Создаёт уровень со сценой, идентификаторами входной и выходной зон и признаком обязательности.
    GameLevel(std::string id,
              std::string name,
              std::shared_ptr<Scene> scene,
              std::string entryZoneId,
              std::string exitZoneId,
              bool mandatory);
    // Переносит сцену, зоны и переходы из существующего уровня в новый объект.
    GameLevel(GameLevel&&) noexcept;
    // Запрещает перемещающее присваивание для уровня.
    GameLevel& operator=(GameLevel&&) noexcept = delete;

    // Возвращает идентификатор уровня.
    const std::string& id() const noexcept;
    // Возвращает название уровня.
    const std::string& name() const noexcept;
    // Возвращает ссылку на сцену уровня для размещения и перемещения объектов.
    Scene& scene() noexcept;
    // Возвращает ссылку на сцену уровня для чтения её параметров и списка объектов.
    const Scene& scene() const noexcept;
    // Возвращает идентификатор входной зоны уровня.
    const std::string& entryZoneId() const noexcept;
    // Возвращает идентификатор выходной зоны уровня.
    const std::string& exitZoneId() const noexcept;
    // Показывает, обязательно ли прохождение уровня для кампании.
    bool mandatory() const noexcept;
    // Возвращает зарегистрированные зоны уровня по их идентификаторам.
    const std::map<std::string, std::shared_ptr<LevelZone>>& zones() const noexcept;
    // Возвращает направленные переходы между зонами уровня.
    const std::vector<ZoneConnection>& connections() const noexcept;

    // Сохраняет копию зоны с уникальным идентификатором и возвращает указатель на неё.
    std::shared_ptr<LevelZone> registerZone(const LevelZone& zone);
    // Добавляет направленный переход между зонами уровня с заданным временем пути и условием доступа.
    void connectZones(const LevelZone& source,
                      const LevelZone& destination,
                      double travelMinutes,
                      std::optional<std::string> requiredFlag = std::nullopt);
    // Находит самый быстрый доступный маршрут между зонами и возвращает путь и время в минутах.
    Route shortestRoute(const std::string& startId, const std::string& endId, const std::set<std::string>& flags) const;
    // Находит зоны, в которые нельзя попасть от входа при заданном наборе флагов.
    std::vector<std::string> findUnreachableZones(const std::set<std::string>& flags) const;
    // Находит переходы, без которых по отдельности нельзя добраться от входа до выхода.
    std::vector<ZoneConnection> findCriticalConnections(const std::set<std::string>& flags) const;

private:
    using Adjacency = std::map<std::string, std::vector<const ZoneConnection*>>;

    // Проверяет, что зона с указанным идентификатором зарегистрирована на уровне.
    void requireZone(const std::string& zoneId) const;
    // Строит список исходящих переходов для каждой зоны с учётом действующих флагов.
    Adjacency accessibleConnections(const std::set<std::string>& flags) const;
    // Находит зоны, достижимые от входа, при необходимости пропуская один заданный переход.
    std::set<std::string> reachableZones(const Adjacency& graph, const ZoneConnection* excluded = nullptr) const;

    std::string id_;
    std::string name_;
    std::shared_ptr<Scene> scene_;
    std::map<std::string, std::shared_ptr<LevelZone>> zones_;
    std::vector<ZoneConnection> connections_;
    std::string entryZoneId_;
    std::string exitZoneId_;
    bool mandatory_;
};

} // namespace gamedev
