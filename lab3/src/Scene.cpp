#include "Scene.h"

#include "Prefab.h"
#include "exceptions.h"

#include <cmath>
#include <utility>

namespace gamedev {
namespace {

void addAssetIds(std::set<std::string>& ids, const GameAsset::References& assets)
{
    for (const auto& asset : assets) {
        ids.insert(asset->id());
    }
}

} // namespace

Scene::Scene(std::string id, std::string name, std::size_t objectLimit, double widthMeters, double heightMeters)
    : id_(std::move(id)),
      name_(std::move(name)),
      objectLimit_(objectLimit),
      widthMeters_(widthMeters),
      heightMeters_(heightMeters)
{
    if (id_.empty() || name_.empty() || !std::isfinite(widthMeters_) || !std::isfinite(heightMeters_) ||
        widthMeters_ <= 0.0 || heightMeters_ <= 0.0) {
        throw ScenePlacementError("A scene requires an identity and positive finite dimensions");
    }
}

const std::string& Scene::id() const noexcept { return id_; }

const std::string& Scene::name() const noexcept { return name_; }

const std::map<std::string, SceneObject>& Scene::objects() const noexcept { return objects_; }

std::size_t Scene::objectLimit() const noexcept { return objectLimit_; }

double Scene::widthMeters() const noexcept { return widthMeters_; }

double Scene::heightMeters() const noexcept { return heightMeters_; }

SceneObject& Scene::placeObject(const SceneObject& sceneObject)
{
    if (objects_.contains(sceneObject.id())) {
        throw ScenePlacementError("The scene already contains an object with that ID");
    }
    if (objects_.size() >= objectLimit_) {
        throw ScenePlacementError("The scene object limit is exhausted");
    }
    validatePlacement(sceneObject, sceneObject.xMeters(), sceneObject.yMeters());
    return objects_.try_emplace(sceneObject.id(), sceneObject).first->second;
}

std::set<std::string> Scene::collectSceneAssetIds() const
{
    std::set<std::string> ids;
    for (const auto& [id, object] : objects_) {
        addAssetIds(ids, object.ownAssets());
        if (object.prefab()) {
            addAssetIds(ids, object.prefab()->assets());
        }
    }
    return ids;
}

void Scene::validatePlacement(const SceneObject& object, double x, double y) const
{
    if (!std::isfinite(x) || !std::isfinite(y) || x < 0.0 || y < 0.0 ||
        object.widthMeters() > widthMeters_ - x || object.heightMeters() > heightMeters_ - y) {
        throw ScenePlacementError("The scene object would be outside the scene");
    }
    for (const auto& entry : objects_) {
        const auto& other = entry.second;
        if (&other != &object && object.overlapsAt(other, x, y)) {
            throw ScenePlacementError("The scene object would collide with " + other.id());
        }
    }
}

} // namespace gamedev
