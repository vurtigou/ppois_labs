#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <string>

namespace gamedev {

// По размерам текстуры оценивает расход памяти и подбирает размеры под заданный предел.
class TextureAsset : public GameAsset {
public:
    struct Dimensions {
        int widthPixels;
        int heightPixels;
    };

    // Создаёт текстуру с заданными размерами, числом байтов на пиксель и количеством уровней детализации.
    TextureAsset(std::string id,
                 std::string name,
                 std::string format,
                 int widthPixels,
                 int heightPixels,
                 int bytesPerPixel,
                 int mipLevels);

    // Возвращает ширину исходной текстуры в пикселях.
    int widthPixels() const noexcept;
    // Возвращает высоту исходной текстуры в пикселях.
    int heightPixels() const noexcept;
    // Возвращает число байтов на пиксель.
    int bytesPerPixel() const noexcept;
    // Возвращает число уровней детализации текстуры.
    int mipLevels() const noexcept;

    // Суммирует объём памяти в байтах по всем уровням детализации текстуры.
    std::uint64_t estimateTextureMemory() const;
    // Рассчитывает новые размеры текстуры с сохранением пропорций в пределах заданной максимальной стороны.
    Dimensions fitTextureDimensions(int maxEdgePixels) const;

private:
    int widthPixels_;
    int heightPixels_;
    int bytesPerPixel_;
    int mipLevels_;
};

} // namespace gamedev
