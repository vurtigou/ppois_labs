#pragma once

#include "SpawnPoint.h"

#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class Encounter;

class LevelZone {
public:
    LevelZone(std::string id, std::string name, double widthMeters, double heightMeters);

    LevelZone(const LevelZone& other);
    LevelZone& operator=(const LevelZone&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    double widthMeters() const noexcept;
    double heightMeters() const noexcept;
    const std::vector<SpawnPoint>& spawnPoints() const noexcept;
    const std::vector<std::shared_ptr<const Encounter>>& encounters() const noexcept;

    void registerEncounter(std::shared_ptr<const Encounter> encounter);
    void placeSpawnPoint(SpawnPoint point);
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
