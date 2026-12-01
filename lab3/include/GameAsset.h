#pragma once

#include "AssetRevision.h"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class AssetCatalog;

class GameAsset {
public:
    using CatalogEntries = std::map<std::string, std::shared_ptr<GameAsset>>;
    using References = std::set<std::shared_ptr<const GameAsset>, std::owner_less<>>;

    struct RevisionDifference {
        bool contentChanged;
        std::int64_t byteDelta;
    };

    GameAsset(std::string id, std::string name, std::string format);
    virtual ~GameAsset();
    GameAsset(const GameAsset&) = delete;
    GameAsset& operator=(const GameAsset&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    const std::string& format() const noexcept;
    const std::vector<std::shared_ptr<const AssetRevision>>& revisions() const noexcept;
    std::optional<int> approvedVersion() const noexcept;
    std::shared_ptr<const AssetRevision> approvedRevision() const noexcept;

    void registerRevision(AssetRevision revision);
    void approveRevision(int version, const AssetCatalog& catalog);
    RevisionDifference compareRevisions(int fromVersion, int toVersion) const;

private:
    friend class AssetCatalog;

    std::shared_ptr<const AssetRevision> findRevision(int version) const noexcept;
    void validateNewRevision(const AssetRevision& revision) const;

    std::string id_;
    std::string name_;
    std::string format_;
    std::vector<std::shared_ptr<const AssetRevision>> revisions_;
    std::optional<int> approvedVersion_;
};

} // namespace gamedev
