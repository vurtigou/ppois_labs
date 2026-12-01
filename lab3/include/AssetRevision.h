#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace gamedev {

class AssetRevision {
public:
    enum class Codec { Raw, RunLength };

    using Bytes = std::vector<std::uint8_t>;
    using Selection = std::map<std::string, std::shared_ptr<const AssetRevision>>;

    AssetRevision(std::string assetId, int version, std::chrono::sys_seconds createdAt, Bytes content);
    AssetRevision(std::string assetId,
                  int version,
                  std::string contentHash,
                  std::uint64_t byteSize,
                  std::chrono::sys_seconds createdAt,
                  Bytes content);

    const std::string& assetId() const noexcept;
    int version() const noexcept;
    const std::string& contentHash() const noexcept;
    std::uint64_t byteSize() const noexcept;
    std::chrono::sys_seconds createdAt() const noexcept;
    const Bytes& content() const noexcept;

    static std::string hashContent(std::span<const std::uint8_t> content);
    bool verifyContent() const;
    AssetRevision repack(Codec codec, std::chrono::sys_seconds onDate) const;

private:
    void validateIdentity() const;

    std::string assetId_;
    int version_;
    std::string contentHash_;
    std::uint64_t byteSize_;
    std::chrono::sys_seconds createdAt_;
    Bytes content_;
};

} // namespace gamedev
