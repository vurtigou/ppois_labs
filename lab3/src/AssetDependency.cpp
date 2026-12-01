#include "AssetDependency.h"

#include "GameAsset.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

AssetDependency::AssetDependency(std::shared_ptr<const GameAsset> owner,
                                 std::shared_ptr<const GameAsset> required,
                                 int minimumVersion)
    : owner_(std::move(owner)), required_(std::move(required)), minimumVersion_(minimumVersion)
{
    if (!owner_ || !required_ || minimumVersion_ <= 0) {
        throw InvalidAssetRevisionError("A resource dependency requires two resources and a positive minimum version");
    }
    if (owner_->id() == required_->id()) {
        throw DependencyCycleError("A resource cannot depend on itself");
    }
}

const GameAsset& AssetDependency::owner() const noexcept { return *owner_; }

const GameAsset& AssetDependency::required() const noexcept { return *required_; }

int AssetDependency::minimumVersion() const noexcept { return minimumVersion_; }

bool AssetDependency::acceptsRevision(const AssetRevision& revision) const noexcept
{
    return revision.assetId() == required_->id() && revision.version() >= minimumVersion_;
}

AssetDependency AssetDependency::mergeVersionRequirements(const AssetDependency& other) const
{
    if (owner_ != other.owner_ || required_ != other.required_) {
        throw ProjectConflictError("Dependency requirements can be merged only for the same resource pair");
    }
    return AssetDependency(owner_, required_, std::max(minimumVersion_, other.minimumVersion_));
}

} // namespace gamedev
