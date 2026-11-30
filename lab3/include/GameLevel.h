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

class GameLevel {
public:
    struct Route {
        std::vector<std::string> zoneIds;
        double travelMinutes;
    };

    GameLevel(std::string id,
              std::string name,
              std::shared_ptr<Scene> scene,
              std::string entryZoneId,
              std::string exitZoneId,
              bool mandatory);
    GameLevel(GameLevel&&) noexcept;
    GameLevel& operator=(GameLevel&&) noexcept = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    Scene& scene() noexcept;
    const Scene& scene() const noexcept;
    const std::string& entryZoneId() const noexcept;
    const std::string& exitZoneId() const noexcept;
    bool mandatory() const noexcept;
    const std::map<std::string, std::shared_ptr<LevelZone>>& zones() const noexcept;
    const std::vector<ZoneConnection>& connections() const noexcept;

    std::shared_ptr<LevelZone> registerZone(const LevelZone& zone);
    void connectZones(const LevelZone& source,
                      const LevelZone& destination,
                      double travelMinutes,
                      std::optional<std::string> requiredFlag = std::nullopt);
    Route shortestRoute(const std::string& startId, const std::string& endId, const std::set<std::string>& flags) const;
    std::vector<std::string> findUnreachableZones(const std::set<std::string>& flags) const;
    std::vector<ZoneConnection> findCriticalConnections(const std::set<std::string>& flags) const;

private:
    using Adjacency = std::map<std::string, std::vector<const ZoneConnection*>>;

    void requireZone(const std::string& zoneId) const;
    Adjacency accessibleConnections(const std::set<std::string>& flags) const;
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
