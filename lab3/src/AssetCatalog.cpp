#include "AssetCatalog.h"

#include "GameDesign.h"
#include "Prefab.h"
#include "Scene.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

AssetCatalog::AssetCatalog(std::string projectId, std::set<std::string> allowedFormats, AssetBudget budget)
    : projectId_(std::move(projectId)), allowedFormats_(std::move(allowedFormats)), budget_(std::move(budget))
{
    if (projectId_.empty() || allowedFormats_.contains("")) {
        throw ProjectConflictError("An asset catalog requires a project ID and valid format names");
    }
}

const std::string& AssetCatalog::projectId() const noexcept { return projectId_; }

const GameAsset::CatalogEntries& AssetCatalog::assets() const noexcept { return assets_; }

const std::vector<AssetDependency>& AssetCatalog::dependencies() const noexcept { return dependencies_; }

const std::set<std::string>& AssetCatalog::allowedFormats() const noexcept { return allowedFormats_; }

const AssetBudget& AssetCatalog::budget() const noexcept { return budget_; }

std::shared_ptr<GameAsset> AssetCatalog::findAsset(const std::string& id) const noexcept
{
    const auto entry = assets_.find(id);
    return entry == assets_.end() ? nullptr : entry->second;
}

AssetRevision::Selection AssetCatalog::approvedRevisions() const
{
    AssetRevision::Selection result;
    for (const auto& [id, asset] : assets_) {
        if (const auto revision = asset->approvedRevision()) {
            result.emplace(id, revision);
        }
    }
    return result;
}

void AssetCatalog::registerAsset(const std::shared_ptr<GameAsset>& asset, AssetRevision revision)
{
    if (!asset || assets_.contains(asset->id()) || !asset->revisions_.empty()) {
        throw ProjectConflictError("Registration requires a new resource with a distinct ID");
    }
    if (!allowedFormats_.contains(asset->format())) {
        throw InvalidAssetRevisionError("This resource format is not allowed in the project");
    }
    asset->validateNewRevision(revision);
    const auto approved = std::make_shared<const AssetRevision>(std::move(revision));
    auto proposedAssets = assets_;
    auto proposedRevisions = approvedRevisions();
    proposedAssets.emplace(asset->id(), asset);
    proposedRevisions.emplace(asset->id(), approved);
    budget_.checkCatalogBudget(proposedAssets, proposedRevisions);

    asset->revisions_.reserve(1);
    assets_.emplace(asset->id(), asset);
    asset->revisions_.push_back(approved);
    asset->approvedVersion_ = approved->version();
}

void AssetCatalog::linkAssets(const GameAsset& owner, const GameAsset& dependency, int minimumVersion)
{
    AssetDependency requirement(requireRegistered(owner), requireRegistered(dependency), minimumVersion);
    const auto position = std::ranges::find_if(dependencies_, [&](const AssetDependency& existing) {
        return &existing.owner() == &owner && &existing.required() == &dependency;
    });
    if (position != dependencies_.end()) {
        *position = position->mergeVersionRequirements(requirement);
        return;
    }
    if (reachesAsset(dependency.id(), owner.id())) {
        throw DependencyCycleError("Adding this requirement would create an asset dependency cycle");
    }
    dependencies_.push_back(std::move(requirement));
}

AssetRevision::Selection AssetCatalog::resolveAssetVersions(const std::set<std::string>& rootAssetIds) const
{
    const auto graph = outgoingDependencies();
    std::vector<std::string> pending(rootAssetIds.begin(), rootAssetIds.end());
    AssetRevision::Selection result;
    while (!pending.empty()) {
        auto id = std::move(pending.back());
        pending.pop_back();
        if (result.contains(id)) {
            continue;
        }
        const auto asset = findAsset(id);
        const auto revision = asset ? asset->approvedRevision() : nullptr;
        if (!revision) {
            throw InvalidAssetRevisionError("A requested resource has no approved revision: " + id);
        }
        result.emplace(id, revision);
        for (const auto* edge : graph.at(id)) {
            const auto selected = edge->required().approvedRevision();
            if (!selected || !edge->acceptsRevision(*selected)) {
                throw InvalidAssetRevisionError("No approved revision meets the minimum for " + edge->required().id());
            }
            pending.push_back(edge->required().id());
        }
    }
    return result;
}

AssetCatalog::RemovalPlan AssetCatalog::planAssetRemoval(const std::string& assetId, const GameDesign& design) const
{
    if (design.projectId() != projectId_ || !assets_.contains(assetId)) {
        throw ProjectConflictError("Removal analysis requires a registered resource and its own project's game design");
    }
    auto affected = collectDependents(assetId);
    RemovalPlan report{affected, {}, {}};
    report.dependentAssetIds.erase(assetId);
    const auto usesAffectedAsset = [&](const GameAsset::References& references) {
        return std::ranges::any_of(references, [&](const auto& asset) {
            return affected.contains(asset->id()) && findAsset(asset->id()).get() == asset.get();
        });
    };
    for (const auto& [id, level] : design.levels()) {
        const auto& scene = level.scene();
        const auto usesResource = [&](const auto& entry) {
            const auto& object = entry.second;
            return usesAffectedAsset(object.ownAssets()) || (object.prefab() && usesAffectedAsset(object.prefab()->assets()));
        };
        if (std::ranges::any_of(scene.objects(), usesResource)) {
            report.affectedSceneIds.insert(scene.id());
            report.affectedLevelIds.insert(id);
        }
    }
    return report;
}

const std::shared_ptr<GameAsset>& AssetCatalog::requireRegistered(const GameAsset& asset) const
{
    const auto found = assets_.find(asset.id());
    if (found == assets_.end() || found->second.get() != &asset) {
        throw ProjectConflictError("The resource does not belong to this project catalog: " + asset.id());
    }
    return found->second;
}

void AssetCatalog::validateApproval(const GameAsset& asset, const std::shared_ptr<const AssetRevision>& revision) const
{
    requireRegistered(asset);
    auto proposed = approvedRevisions();
    proposed.insert_or_assign(asset.id(), revision);
    budget_.checkCatalogBudget(assets_, proposed);
}

AssetCatalog::Outgoing AssetCatalog::outgoingDependencies() const
{
    Outgoing graph;
    for (const auto& entry : assets_) {
        graph.try_emplace(entry.first);
    }
    for (const auto& edge : dependencies_) {
        graph.at(edge.owner().id()).push_back(&edge);
    }
    return graph;
}

bool AssetCatalog::reachesAsset(const std::string& origin, const std::string& target) const
{
    const auto graph = outgoingDependencies();
    std::set<std::string> visited{origin};
    std::vector<const std::string*> pending{&origin};
    for (std::size_t index = 0; index < pending.size(); ++index) {
        const auto& id = *pending[index];
        if (id == target) {
            return true;
        }
        for (const auto* edge : graph.at(id)) {
            const auto& requiredId = edge->required().id();
            if (visited.insert(requiredId).second) {
                pending.push_back(&requiredId);
            }
        }
    }
    return false;
}

std::set<std::string> AssetCatalog::collectDependents(const std::string& assetId) const
{
    std::map<std::string, std::vector<const std::string*>> reverse;
    for (const auto& edge : dependencies_) {
        reverse[edge.required().id()].push_back(&edge.owner().id());
    }
    std::set<std::string> visited{assetId};
    std::vector<const std::string*> pending{&assetId};
    for (std::size_t index = 0; index < pending.size(); ++index) {
        const auto next = reverse.find(*pending[index]);
        if (next == reverse.end()) {
            continue;
        }
        for (const auto* owner : next->second) {
            if (visited.insert(*owner).second) {
                pending.push_back(owner);
            }
        }
    }
    return visited;
}

} // namespace gamedev
