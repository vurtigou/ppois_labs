#include "TextureAsset.h"

#include "exceptions.h"

#include <algorithm>
#include <bit>
#include <limits>
#include <utility>

namespace gamedev {
namespace {

constexpr int mipmapReduction = 2;

int scaledEdge(int edge, int maxOriginalEdge, int maxEdgePixels)
{
    const auto numerator = static_cast<std::uint64_t>(edge) * maxEdgePixels;
    const auto rounded = (numerator + maxOriginalEdge / mipmapReduction) / maxOriginalEdge;
    return std::max(1, static_cast<int>(rounded));
}

} // namespace

TextureAsset::TextureAsset(std::string id,
                           std::string name,
                           std::string format,
                           int widthPixels,
                           int heightPixels,
                           int bytesPerPixel,
                           int mipLevels)
    : GameAsset(std::move(id), std::move(name), std::move(format)),
      widthPixels_(widthPixels),
      heightPixels_(heightPixels),
      bytesPerPixel_(bytesPerPixel),
      mipLevels_(mipLevels)
{
    if (widthPixels_ <= 0 || heightPixels_ <= 0 || bytesPerPixel_ <= 0 || mipLevels_ <= 0) {
        throw InvalidAssetRevisionError("Texture dimensions, pixel size and mip level count must be positive");
    }
    const auto longest = static_cast<unsigned>(std::max(widthPixels_, heightPixels_));
    if (mipLevels_ > std::bit_width(longest)) {
        throw InvalidAssetRevisionError("The texture requests more levels than its full mip chain");
    }
}

int TextureAsset::widthPixels() const noexcept { return widthPixels_; }

int TextureAsset::heightPixels() const noexcept { return heightPixels_; }

int TextureAsset::bytesPerPixel() const noexcept { return bytesPerPixel_; }

int TextureAsset::mipLevels() const noexcept { return mipLevels_; }

std::uint64_t TextureAsset::estimateTextureMemory() const
{
    const auto pixelBytes = static_cast<std::uint64_t>(bytesPerPixel_);
    auto width = widthPixels_;
    auto height = heightPixels_;
    std::uint64_t total = 0;
    for (int level = 0; level < mipLevels_; ++level) {
        const auto pixels = static_cast<std::uint64_t>(width) * height;
        if (pixels > (std::numeric_limits<std::uint64_t>::max() - total) / pixelBytes) {
            throw AssetBudgetExceededError("The texture mip chain exceeds the supported memory size");
        }
        total += pixels * pixelBytes;
        width = std::max(1, width / mipmapReduction);
        height = std::max(1, height / mipmapReduction);
    }
    return total;
}

TextureAsset::Dimensions TextureAsset::fitTextureDimensions(int maxEdgePixels) const
{
    if (maxEdgePixels <= 0) {
        throw InvalidAssetRevisionError("The maximum texture edge must be positive");
    }
    const auto longest = std::max(widthPixels_, heightPixels_);
    if (longest <= maxEdgePixels) {
        return {widthPixels_, heightPixels_};
    }
    return {scaledEdge(widthPixels_, longest, maxEdgePixels), scaledEdge(heightPixels_, longest, maxEdgePixels)};
}

} // namespace gamedev
