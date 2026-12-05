#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace gamedev {

// Проверяет, укладываются ли выбранные ресурсы в лимиты размера и памяти.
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

    // Задаёт пределы размера каталога, памяти текстур, объёма аудио и размера ресурсов каждого формата.
    AssetBudget(std::uint64_t maxTotalBytes,
                std::uint64_t maxTextureMemoryBytes,
                std::uint64_t maxAudioBytes,
                std::map<std::string, std::uint64_t> formatByteCaps = {});

    // Возвращает предельный суммарный размер ресурсов в байтах.
    std::uint64_t maxTotalBytes() const noexcept;
    // Возвращает предел памяти текстур в байтах.
    std::uint64_t maxTextureMemoryBytes() const noexcept;
    // Возвращает предельный суммарный размер аудиоресурсов в байтах.
    std::uint64_t maxAudioBytes() const noexcept;
    // Возвращает ограничения размера в байтах для отдельных форматов.
    const std::map<std::string, std::uint64_t>& formatByteCaps() const noexcept;

    // Подсчитывает расход по выбранным версиям ресурсов и проверяет общие и отдельные лимиты каталога.
    Usage checkCatalogBudget(const GameAsset::CatalogEntries& assets, const AssetRevision::Selection& revisions) const;
    // Подбирает крупнейшие версии ресурсов и показывает, хватит ли их суммарного объёма для требуемой экономии.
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
