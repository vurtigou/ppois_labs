#pragma once

#include "GameAsset.h"

#include <memory>
#include <string>

namespace gamedev {

class Prefab;
class Scene;

class SceneObject {
public:
    SceneObject(std::string id,
                double xMeters,
                double yMeters,
                double widthMeters,
                double heightMeters,
                std::shared_ptr<const Prefab> prefab = nullptr,
                GameAsset::References ownAssets = {});
    SceneObject(const SceneObject& other);
    SceneObject& operator=(const SceneObject&) = delete;

    const std::string& id() const noexcept;
    double xMeters() const noexcept;
    double yMeters() const noexcept;
    double widthMeters() const noexcept;
    double heightMeters() const noexcept;
    const std::shared_ptr<const Prefab>& prefab() const noexcept;
    const GameAsset::References& ownAssets() const noexcept;

    bool collidesWith(const SceneObject& other) const noexcept;
    void moveWithinScene(Scene& scene, double x, double y);

private:
    friend class Scene;

    bool overlapsAt(const SceneObject& other, double x, double y) const noexcept;

    std::string id_;
    double xMeters_;
    double yMeters_;
    double widthMeters_;
    double heightMeters_;
    std::shared_ptr<const Prefab> prefab_;
    GameAsset::References ownAssets_;
};

} // namespace gamedev
