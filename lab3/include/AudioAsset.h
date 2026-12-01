#pragma once

#include "GameAsset.h"

#include <cstdint>
#include <string>

namespace gamedev {

class AudioAsset : public GameAsset {
public:
    AudioAsset(std::string id,
               std::string name,
               std::string format,
               double durationSeconds,
               int sampleRateHz,
               int channels,
               int bitsPerSample);

    double durationSeconds() const noexcept;
    int sampleRateHz() const noexcept;
    int channels() const noexcept;
    int bitsPerSample() const noexcept;

    std::uint64_t estimatePcmBytes() const;
    std::uint64_t fitAudioBitrate(std::uint64_t maxBytes) const noexcept;

private:
    double durationSeconds_;
    int sampleRateHz_;
    int channels_;
    int bitsPerSample_;
};

} // namespace gamedev
