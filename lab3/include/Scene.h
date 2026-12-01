#pragma once

#include "SceneObject.h"

#include <cstddef>
#include <map>
#include <set>
#include <string>

namespace gamedev {

class Scene {
public:
    Scene(std::string id, std::string name, std::size_t objectLimit, double widthMeters, double heightMeters);
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    const std::map<std::string, SceneObject>& objects() const noexcept;
    std::size_t objectLimit() const noexcept;
    double widthMeters() const noexcept;
    double heightMeters() const noexcept;

    SceneObject& placeObject(const SceneObject& sceneObject);
    std::set<std::string> collectSceneAssetIds() const;

private:
    friend class SceneObject;

    void validatePlacement(const SceneObject& object, double x, double y) const;

    std::string id_;
    std::string name_;
    std::map<std::string, SceneObject> objects_;
    std::size_t objectLimit_;
    double widthMeters_;
    double heightMeters_;
};

} // namespace gamedev
