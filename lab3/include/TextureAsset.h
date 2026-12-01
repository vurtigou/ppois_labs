#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <string>

namespace gamedev {

class TextureAsset : public GameAsset {
public:
    struct Dimensions {
        int widthPixels;
        int heightPixels;
    };

    TextureAsset(std::string id,
                 std::string name,
                 std::string format,
                 int widthPixels,
                 int heightPixels,
                 int bytesPerPixel,
                 int mipLevels);

    int widthPixels() const noexcept;
    int heightPixels() const noexcept;
    int bytesPerPixel() const noexcept;
    int mipLevels() const noexcept;

    std::uint64_t estimateTextureMemory() const;
    Dimensions fitTextureDimensions(int maxEdgePixels) const;

private:
    int widthPixels_;
    int heightPixels_;
    int bytesPerPixel_;
    int mipLevels_;
};

} // namespace gamedev
