#include "AssetRevision.h"

#include "exceptions.h"

#include <limits>
#include <utility>

namespace gamedev {
namespace {

constexpr std::uint64_t fnvOffset = 14695981039346656037ULL;
constexpr std::uint64_t fnvPrime = 1099511628211ULL;
constexpr std::size_t hashHexDigits = 16;
constexpr std::size_t bitsPerHexDigit = 4;
constexpr std::uint64_t hexDigitMask = 0x0F;

AssetRevision::Bytes encodeRuns(const AssetRevision::Bytes& input)
{
    AssetRevision::Bytes packed;
    constexpr auto maxRun = std::numeric_limits<std::uint8_t>::max();
    for (std::size_t start = 0; start < input.size();) {
        std::uint8_t length = 1;
        const auto value = input[start];
        while (length < maxRun && length < input.size() - start && input[start + length] == value) {
            ++length;
        }
        packed.push_back(length);
        packed.push_back(value);
        start += length;
    }
    return packed;
}

} // namespace

AssetRevision::AssetRevision(std::string assetId, int version, std::chrono::sys_seconds createdAt, Bytes content)
    : assetId_(std::move(assetId)),
      version_(version),
      contentHash_(hashContent(content)),
      byteSize_(content.size()),
      createdAt_(createdAt),
      content_(std::move(content))
{
    validateIdentity();
}

AssetRevision::AssetRevision(std::string assetId,
                             int version,
                             std::string contentHash,
                             std::uint64_t byteSize,
                             std::chrono::sys_seconds createdAt,
                             Bytes content)
    : assetId_(std::move(assetId)),
      version_(version),
      contentHash_(std::move(contentHash)),
      byteSize_(byteSize),
      createdAt_(createdAt),
      content_(std::move(content))
{
    validateIdentity();
}

const std::string& AssetRevision::assetId() const noexcept { return assetId_; }

int AssetRevision::version() const noexcept { return version_; }

const std::string& AssetRevision::contentHash() const noexcept { return contentHash_; }

std::uint64_t AssetRevision::byteSize() const noexcept { return byteSize_; }

std::chrono::sys_seconds AssetRevision::createdAt() const noexcept { return createdAt_; }

const AssetRevision::Bytes& AssetRevision::content() const noexcept { return content_; }

std::string AssetRevision::hashContent(std::span<const std::uint8_t> content)
{
    auto checksum = fnvOffset;
    for (const auto byte : content) {
        checksum = (checksum ^ byte) * fnvPrime;
    }
    constexpr auto digits = "0123456789abcdef";
    std::string result(hashHexDigits, '0');
    for (auto digit = result.rbegin(); digit != result.rend(); ++digit) {
        *digit = digits[checksum & hexDigitMask];
        checksum >>= bitsPerHexDigit;
    }
    return result;
}

bool AssetRevision::verifyContent() const
{
    return byteSize_ == content_.size() && contentHash_ == hashContent(content_);
}

AssetRevision AssetRevision::repack(Codec codec, std::chrono::sys_seconds onDate) const
{
    if (!verifyContent() || version_ == std::numeric_limits<int>::max() || onDate < createdAt_) {
        throw InvalidAssetRevisionError("Repacking requires an intact revision, an available version and a valid date");
    }
    switch (codec) {
    case Codec::Raw:
        return AssetRevision(assetId_, version_ + 1, onDate, content_);
    case Codec::RunLength:
        return AssetRevision(assetId_, version_ + 1, onDate, encodeRuns(content_));
    }
    throw InvalidAssetRevisionError("Unknown resource codec");
}

void AssetRevision::validateIdentity() const
{
    if (assetId_.empty() || version_ <= 0) {
        throw InvalidAssetRevisionError("A revision requires an asset ID and a positive version");
    }
}

} // namespace gamedev
