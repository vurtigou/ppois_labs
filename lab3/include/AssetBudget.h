#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace gamedev {

class AssetBudget {
public:
    struct Usage {
        std::uint64_t totalBytes{};
        std::uint64_t textureMemoryBytes{};
        std::uint64_t audioBytes{};
        std::map<std::string, std::uint64_t> bytesByFormat;
    };

    struct SavingsPlan {
        std::vector<std::string> assetIds;
        std::uint64_t coveredBytes{};
        bool sufficient{};
    };

    AssetBudget(std::uint64_t maxTotalBytes,
                std::uint64_t maxTextureMemoryBytes,
                std::uint64_t maxAudioBytes,
                std::map<std::string, std::uint64_t> formatByteCaps = {});

    std::uint64_t maxTotalBytes() const noexcept;
    std::uint64_t maxTextureMemoryBytes() const noexcept;
    std::uint64_t maxAudioBytes() const noexcept;
    const std::map<std::string, std::uint64_t>& formatByteCaps() const noexcept;

    Usage checkCatalogBudget(const GameAsset::CatalogEntries& assets, const AssetRevision::Selection& revisions) const;
    SavingsPlan recommendSpaceSavings(const GameAsset::CatalogEntries& assets,
                                      const AssetRevision::Selection& revisions,
                                      std::uint64_t bytesNeeded) const;

private:
    std::uint64_t maxTotalBytes_;
    std::uint64_t maxTextureMemoryBytes_;
    std::uint64_t maxAudioBytes_;
    std::map<std::string, std::uint64_t> formatByteCaps_;
};

} // namespace gamedev
