#include "SceneObject.h"

#include "Scene.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace gamedev {
namespace {

bool overlapsAxis(double start, double length, double otherStart, double otherLength) noexcept
{
    if (start <= otherStart) {
        return static_cast<long double>(otherStart) - start < length;
    }
    return static_cast<long double>(start) - otherStart < otherLength;
}

} // namespace

SceneObject::SceneObject(std::string id,
                         double xMeters,
                         double yMeters,
                         double widthMeters,
                         double heightMeters,
                         std::shared_ptr<const Prefab> prefab,
                         GameAsset::References ownAssets)
    : id_(std::move(id)),
      xMeters_(xMeters),
      yMeters_(yMeters),
      widthMeters_(widthMeters),
      heightMeters_(heightMeters),
      prefab_(std::move(prefab)),
      ownAssets_(std::move(ownAssets))
{
    if (id_.empty() || !std::isfinite(xMeters_) || !std::isfinite(yMeters_) ||
        !std::isfinite(widthMeters_) || !std::isfinite(heightMeters_) || widthMeters_ <= 0.0 || heightMeters_ <= 0.0) {
        throw ScenePlacementError("A scene object requires an ID, finite coordinates and positive dimensions");
    }
    if (std::ranges::any_of(ownAssets_, [](const auto& asset) { return !asset; })) {
        throw ScenePlacementError("A scene object cannot reference a missing asset");
    }
}

SceneObject::SceneObject(const SceneObject& other) = default;

const std::string& SceneObject::id() const noexcept { return id_; }

double SceneObject::xMeters() const noexcept { return xMeters_; }

double SceneObject::yMeters() const noexcept { return yMeters_; }

double SceneObject::widthMeters() const noexcept { return widthMeters_; }

double SceneObject::heightMeters() const noexcept { return heightMeters_; }

const std::shared_ptr<const Prefab>& SceneObject::prefab() const noexcept { return prefab_; }

const GameAsset::References& SceneObject::ownAssets() const noexcept { return ownAssets_; }

bool SceneObject::collidesWith(const SceneObject& other) const noexcept
{
    return overlapsAt(other, xMeters_, yMeters_);
}

void SceneObject::moveWithinScene(Scene& scene, double x, double y)
{
    const auto found = scene.objects_.find(id_);
    if (found == scene.objects_.end() || &found->second != this) {
        throw ScenePlacementError("Only an object owned by this scene can be moved within it");
    }
    scene.validatePlacement(*this, x, y);
    xMeters_ = x;
    yMeters_ = y;
}

bool SceneObject::overlapsAt(const SceneObject& other, double x, double y) const noexcept
{
    return overlapsAxis(x, widthMeters_, other.xMeters_, other.widthMeters_) &&
           overlapsAxis(y, heightMeters_, other.yMeters_, other.heightMeters_);
}

} // namespace gamedev
