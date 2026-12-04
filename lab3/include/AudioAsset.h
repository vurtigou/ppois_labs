#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <string>

namespace gamedev {

// По параметрам звука оценивает размер несжатых данных и допустимый битрейт.
class AudioAsset : public GameAsset {
public:
    // Создаёт аудиоресурс с заданными длительностью, частотой, числом каналов и разрядностью.
    AudioAsset(std::string id,
               std::string name,
               std::string format,
               double durationSeconds,
               int sampleRateHz,
               int channels,
               int bitsPerSample);

    // Возвращает длительность звука в секундах.
    double durationSeconds() const noexcept;
    // Возвращает частоту дискретизации в герцах.
    int sampleRateHz() const noexcept;
    // Возвращает число звуковых каналов.
    int channels() const noexcept;
    // Возвращает число бит на один отсчёт одного канала.
    int bitsPerSample() const noexcept;

    // Вычисляет размер несжатого звука в байтах по длительности, частоте, числу каналов и разрядности.
    std::uint64_t estimatePcmBytes() const;
    // Рассчитывает максимальный целый битрейт, при котором звук заданной длительности помещается в лимит байтов.
    std::uint64_t fitAudioBitrate(std::uint64_t maxBytes) const noexcept;

private:
    double durationSeconds_;
    int sampleRateHz_;
    int channels_;
    int bitsPerSample_;
};

} // namespace gamedev
