#include "GameAsset.h"

#include "AssetCatalog.h"
#include "exceptions.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace gamedev {

GameAsset::GameAsset(std::string id, std::string name, std::string format)
    : id_(std::move(id)), name_(std::move(name)), format_(std::move(format))
{
    if (id_.empty() || name_.empty() || format_.empty()) {
        throw InvalidAssetRevisionError("A resource requires an ID, a name and a format");
    }
}

GameAsset::~GameAsset() = default;

const std::string& GameAsset::id() const noexcept { return id_; }

const std::string& GameAsset::name() const noexcept { return name_; }

const std::string& GameAsset::format() const noexcept { return format_; }

const std::vector<std::shared_ptr<const AssetRevision>>& GameAsset::revisions() const noexcept { return revisions_; }

std::optional<int> GameAsset::approvedVersion() const noexcept { return approvedVersion_; }

std::shared_ptr<const AssetRevision> GameAsset::approvedRevision() const noexcept
{
    return approvedVersion_ ? findRevision(*approvedVersion_) : nullptr;
}

void GameAsset::registerRevision(AssetRevision revision)
{
    if (!approvedVersion_) {
        throw InvalidAssetRevisionError("Register the first revision through the resource catalog");
    }
    validateNewRevision(revision);
    revisions_.push_back(std::make_shared<const AssetRevision>(std::move(revision)));
}

void GameAsset::approveRevision(int version, const AssetCatalog& catalog)
{
    const auto revision = findRevision(version);
    if (!revision || !approvedVersion_ || version <= *approvedVersion_ || !revision->verifyContent()) {
        throw InvalidAssetRevisionError("Approval requires an intact revision newer than the approved version");
    }
    catalog.validateApproval(*this, revision);
    approvedVersion_ = version;
}

GameAsset::RevisionDifference GameAsset::compareRevisions(int fromVersion, int toVersion) const
{
    const auto from = findRevision(fromVersion);
    const auto to = findRevision(toVersion);
    if (!from || !to) {
        throw InvalidAssetRevisionError("Both revisions must exist to compare them");
    }
    const auto high = std::max(from->byteSize(), to->byteSize());
    const auto low = std::min(from->byteSize(), to->byteSize());
    if (high - low > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        throw InvalidAssetRevisionError("The revision size difference exceeds the supported range");
    }
    const auto difference = static_cast<std::int64_t>(high - low);
    return {from->contentHash() != to->contentHash(), to->byteSize() < from->byteSize() ? -difference : difference};
}

std::shared_ptr<const AssetRevision> GameAsset::findRevision(int version) const noexcept
{
    const auto found = std::ranges::find_if(revisions_, [version](const auto& item) { return item->version() == version; });
    return found == revisions_.end() ? nullptr : *found;
}

void GameAsset::validateNewRevision(const AssetRevision& revision) const
{
    if (revision.assetId() != id_ || findRevision(revision.version()) || !revision.verifyContent()) {
        throw InvalidAssetRevisionError("A new revision must belong to this resource, be unique and pass integrity checks");
    }
}

} // namespace gamedev
