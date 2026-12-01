#pragma once

#include <memory>

namespace gamedev {

class AssetRevision;
class GameAsset;

class AssetDependency {
public:
    AssetDependency(std::shared_ptr<const GameAsset> owner,
                    std::shared_ptr<const GameAsset> required,
                    int minimumVersion);

    const GameAsset& owner() const noexcept;
    const GameAsset& required() const noexcept;
    int minimumVersion() const noexcept;

    bool acceptsRevision(const AssetRevision& revision) const noexcept;
    AssetDependency mergeVersionRequirements(const AssetDependency& other) const;

private:
    std::shared_ptr<const GameAsset> owner_;
    std::shared_ptr<const GameAsset> required_;
    int minimumVersion_;
};

} // namespace gamedev
