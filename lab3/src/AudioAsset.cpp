#include "AudioAsset.h"

#include "exceptions.h"

#include <cmath>
#include <limits>
#include <utility>

namespace gamedev {
namespace {

constexpr std::uint64_t bitsPerByte = 8;
constexpr auto largestSize = std::numeric_limits<std::uint64_t>::max();
constexpr double exclusiveSizeLimit = 0x1p64;
constexpr std::uint64_t exactDoubleIntegerLimit = 1ULL << std::numeric_limits<double>::digits;

} // namespace

AudioAsset::AudioAsset(std::string id,
                       std::string name,
                       std::string format,
                       double durationSeconds,
                       int sampleRateHz,
                       int channels,
                       int bitsPerSample)
    : GameAsset(std::move(id), std::move(name), std::move(format)),
      durationSeconds_(durationSeconds),
      sampleRateHz_(sampleRateHz),
      channels_(channels),
      bitsPerSample_(bitsPerSample)
{
    if (!std::isfinite(durationSeconds_) || durationSeconds_ <= 0.0 || sampleRateHz_ <= 0 ||
        channels_ <= 0 || bitsPerSample_ <= 0) {
        throw InvalidAssetRevisionError("Audio duration, sampling rate, channels and sample size must be positive");
    }
}

double AudioAsset::durationSeconds() const noexcept { return durationSeconds_; }

int AudioAsset::sampleRateHz() const noexcept { return sampleRateHz_; }

int AudioAsset::channels() const noexcept { return channels_; }

int AudioAsset::bitsPerSample() const noexcept { return bitsPerSample_; }

std::uint64_t AudioAsset::estimatePcmBytes() const
{
    const auto sampleCount = std::ceil(durationSeconds_ * sampleRateHz_);
    if (sampleCount >= exclusiveSizeLimit) {
        throw AssetBudgetExceededError("The PCM sample count exceeds the supported range");
    }
    const auto frames = static_cast<std::uint64_t>(sampleCount);
    const auto frameBits = static_cast<std::uint64_t>(channels_) * bitsPerSample_;
    const auto frameBytes = frameBits / bitsPerByte;
    const auto excessBits = frameBits % bitsPerByte;
    const auto tailBits = (frames % bitsPerByte) * excessBits;
    const auto extraBytes = (frames / bitsPerByte) * excessBits + (tailBits + bitsPerByte - 1) / bitsPerByte;
    if (frameBytes != 0 && frames > (largestSize - extraBytes) / frameBytes) {
        throw AssetBudgetExceededError("The PCM audio size exceeds the supported range");
    }
    return frames * frameBytes + extraBytes;
}

std::uint64_t AudioAsset::fitAudioBitrate(std::uint64_t maxBytes) const noexcept
{
    const auto bitrate = static_cast<double>(maxBytes) * bitsPerByte / durationSeconds_;
    if (maxBytes < exactDoubleIntegerLimit && bitrate < exactDoubleIntegerLimit) {
        return static_cast<std::uint64_t>(bitrate);
    }
    const auto preciseBitrate = static_cast<long double>(maxBytes) * bitsPerByte / durationSeconds_;
    if (preciseBitrate >= exclusiveSizeLimit) {
        return largestSize;
    }
    return static_cast<std::uint64_t>(preciseBitrate);
}

} // namespace gamedev
