#pragma once

#include "SceneObject.h"

#include <cstdint>
#include <memory>
#include <string>

namespace gamedev {

class Prefab : public std::enable_shared_from_this<Prefab> {
public:
    Prefab(std::string id, std::string name, double defaultWidthMeters, double defaultHeightMeters, GameAsset::References assets);
    Prefab(const Prefab&) = delete;
    Prefab& operator=(const Prefab&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    double defaultWidthMeters() const noexcept;
    double defaultHeightMeters() const noexcept;
    const GameAsset::References& assets() const noexcept;

    SceneObject instantiate(std::string objectId, double x, double y, double scale) const;
    std::uint64_t estimatePrefabBytes(const AssetRevision::Selection& revisionByAsset) const;

private:
    std::string id_;
    std::string name_;
    double defaultWidthMeters_;
    double defaultHeightMeters_;
    GameAsset::References assets_;
};

} // namespace gamedev
