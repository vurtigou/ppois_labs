#include "Prefab.h"

#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>

namespace gamedev {

Prefab::Prefab(
    std::string id, std::string name, double defaultWidthMeters, double defaultHeightMeters, GameAsset::References assets)
    : id_(std::move(id)),
      name_(std::move(name)),
      defaultWidthMeters_(defaultWidthMeters),
      defaultHeightMeters_(defaultHeightMeters),
      assets_(std::move(assets))
{
    if (id_.empty() || name_.empty() || !std::isfinite(defaultWidthMeters_) || !std::isfinite(defaultHeightMeters_) ||
        defaultWidthMeters_ <= 0.0 || defaultHeightMeters_ <= 0.0) {
        throw ScenePlacementError("A prefab requires an identity and positive finite dimensions");
    }
    if (std::ranges::any_of(assets_, [](const auto& asset) { return !asset; })) {
        throw ScenePlacementError("A prefab cannot reference a missing asset");
    }
}

const std::string& Prefab::id() const noexcept { return id_; }

const std::string& Prefab::name() const noexcept { return name_; }

double Prefab::defaultWidthMeters() const noexcept { return defaultWidthMeters_; }

double Prefab::defaultHeightMeters() const noexcept { return defaultHeightMeters_; }

const GameAsset::References& Prefab::assets() const noexcept { return assets_; }

SceneObject Prefab::instantiate(std::string objectId, double x, double y, double scale) const
{
    const auto self = weak_from_this().lock();
    if (!self || !std::isfinite(scale) || scale <= 0.0) {
        throw ScenePlacementError("Instantiation requires a shared prefab and a positive finite scale");
    }
    return SceneObject(std::move(objectId), x, y, defaultWidthMeters_ * scale, defaultHeightMeters_ * scale, self);
}

std::uint64_t Prefab::estimatePrefabBytes(const AssetRevision::Selection& revisionByAsset) const
{
    std::set<std::string> counted;
    std::uint64_t total = 0;
    for (const auto& asset : assets_) {
        const auto& id = asset->id();
        if (!counted.insert(id).second) {
            continue;
        }
        const auto entry = revisionByAsset.find(id);
        if (entry == revisionByAsset.end() || !entry->second || entry->second->assetId() != id) {
            throw InvalidAssetRevisionError("The prefab requires a selected revision of " + id);
        }
        const auto bytes = entry->second->byteSize();
        if (bytes > std::numeric_limits<std::uint64_t>::max() - total) {
            throw AssetBudgetExceededError("The prefab resource size exceeds the supported range");
        }
        total += bytes;
    }
    return total;
}

} // namespace gamedev
