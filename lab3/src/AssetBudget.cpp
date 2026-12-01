#include "AssetBudget.h"

#include "AudioAsset.h"
#include "TextureAsset.h"
#include "exceptions.h"

#include <algorithm>
#include <limits>
#include <string_view>
#include <utility>

namespace gamedev {
namespace {

const GameAsset& checkedAsset(const GameAsset::CatalogEntries& assets,
                              const std::string& id,
                              const std::shared_ptr<const AssetRevision>& revision)
{
    const auto found = assets.find(id);
    if (found == assets.end() || !found->second || found->second->id() != id || !revision || revision->assetId() != id) {
        throw InvalidAssetRevisionError("The selected revision does not belong to a catalog resource: " + id);
    }
    return *found->second;
}

void consume(std::uint64_t& total, std::uint64_t bytes, std::uint64_t limit, std::string_view category)
{
    if (bytes > limit - total) {
        throw AssetBudgetExceededError("The resource budget is exceeded for " + std::string(category));
    }
    total += bytes;
}

} // namespace

AssetBudget::AssetBudget(std::uint64_t maxTotalBytes,
                         std::uint64_t maxTextureMemoryBytes,
                         std::uint64_t maxAudioBytes,
                         std::map<std::string, std::uint64_t> formatByteCaps)
    : maxTotalBytes_(maxTotalBytes),
      maxTextureMemoryBytes_(maxTextureMemoryBytes),
      maxAudioBytes_(maxAudioBytes),
      formatByteCaps_(std::move(formatByteCaps))
{
    if (formatByteCaps_.contains("")) {
        throw AssetBudgetExceededError("A per-format budget requires a format name");
    }
}

std::uint64_t AssetBudget::maxTotalBytes() const noexcept { return maxTotalBytes_; }

std::uint64_t AssetBudget::maxTextureMemoryBytes() const noexcept { return maxTextureMemoryBytes_; }

std::uint64_t AssetBudget::maxAudioBytes() const noexcept { return maxAudioBytes_; }

const std::map<std::string, std::uint64_t>& AssetBudget::formatByteCaps() const noexcept { return formatByteCaps_; }

AssetBudget::Usage AssetBudget::checkCatalogBudget(
    const GameAsset::CatalogEntries& assets, const AssetRevision::Selection& revisions) const
{
    Usage usage;
    for (const auto& [id, revision] : revisions) {
        const auto& asset = checkedAsset(assets, id, revision);
        const auto bytes = revision->byteSize();
        consume(usage.totalBytes, bytes, maxTotalBytes_, "total storage");
        if (const auto* texture = dynamic_cast<const TextureAsset*>(&asset)) {
            consume(usage.textureMemoryBytes, texture->estimateTextureMemory(), maxTextureMemoryBytes_, "texture memory");
        } else if (dynamic_cast<const AudioAsset*>(&asset)) {
            consume(usage.audioBytes, bytes, maxAudioBytes_, "audio storage");
        }
        const auto formatCap = formatByteCaps_.find(asset.format());
        const auto limit = formatCap == formatByteCaps_.end() ? maxTotalBytes_ : formatCap->second;
        consume(usage.bytesByFormat[asset.format()], bytes, limit, asset.format());
    }
    return usage;
}

AssetBudget::SavingsPlan AssetBudget::recommendSpaceSavings(
    const GameAsset::CatalogEntries& assets, const AssetRevision::Selection& revisions, std::uint64_t bytesNeeded) const
{
    std::vector<std::pair<std::string, std::uint64_t>> candidates;
    for (const auto& [id, revision] : revisions) {
        checkedAsset(assets, id, revision);
        if (revision->byteSize() > 0) {
            candidates.emplace_back(id, revision->byteSize());
        }
    }
    std::ranges::sort(candidates, [](const auto& left, const auto& right) {
        return left.second == right.second ? left.first < right.first : left.second > right.second;
    });

    SavingsPlan plan;
    for (const auto& [id, bytes] : candidates) {
        if (plan.coveredBytes >= bytesNeeded) {
            break;
        }
        consume(plan.coveredBytes, bytes, std::numeric_limits<std::uint64_t>::max(), "saving estimate");
        plan.assetIds.push_back(id);
    }
    plan.sufficient = plan.coveredBytes >= bytesNeeded;
    return plan;
}

} // namespace gamedev
