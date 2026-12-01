#pragma once

#include "AssetBudget.h"
#include "AssetDependency.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class GameDesign;

class AssetCatalog {
public:
    struct RemovalPlan {
        std::set<std::string> dependentAssetIds;
        std::set<std::string> affectedSceneIds;
        std::set<std::string> affectedLevelIds;
    };

    AssetCatalog(std::string projectId, std::set<std::string> allowedFormats, AssetBudget budget);
    AssetCatalog(const AssetCatalog&) = delete;
    AssetCatalog& operator=(const AssetCatalog&) = delete;

    const std::string& projectId() const noexcept;
    const GameAsset::CatalogEntries& assets() const noexcept;
    const std::vector<AssetDependency>& dependencies() const noexcept;
    const std::set<std::string>& allowedFormats() const noexcept;
    const AssetBudget& budget() const noexcept;
    std::shared_ptr<GameAsset> findAsset(const std::string& id) const noexcept;
    AssetRevision::Selection approvedRevisions() const;

    void registerAsset(const std::shared_ptr<GameAsset>& asset, AssetRevision revision);
    void linkAssets(const GameAsset& owner, const GameAsset& dependency, int minimumVersion);
    AssetRevision::Selection resolveAssetVersions(const std::set<std::string>& rootAssetIds) const;
    RemovalPlan planAssetRemoval(const std::string& assetId, const GameDesign& design) const;

private:
    friend class GameAsset;

    using Outgoing = std::map<std::string, std::vector<const AssetDependency*>>;

    const std::shared_ptr<GameAsset>& requireRegistered(const GameAsset& asset) const;
    void validateApproval(const GameAsset& asset, const std::shared_ptr<const AssetRevision>& revision) const;
    Outgoing outgoingDependencies() const;
    bool reachesAsset(const std::string& origin, const std::string& target) const;
    std::set<std::string> collectDependents(const std::string& assetId) const;

    std::string projectId_;
    GameAsset::CatalogEntries assets_;
    std::vector<AssetDependency> dependencies_;
    std::set<std::string> allowedFormats_;
    AssetBudget budget_;
};

} // namespace gamedev
