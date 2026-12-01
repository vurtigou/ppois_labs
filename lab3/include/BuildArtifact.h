#pragma once

#include "AssetRevision.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gamedev {

class BuildArtifact {
public:
    using Bytes = AssetRevision::Bytes;
    using Bundle = std::vector<BuildArtifact>;

    BuildArtifact(std::string name, Bytes blob, std::string manifestKey);
    BuildArtifact(std::string name, Bytes blob, std::string checksum, std::string manifestKey, std::uint64_t byteSize);

    const std::string& name() const noexcept;
    const Bytes& blob() const noexcept;
    const std::string& checksum() const noexcept;
    const std::string& manifestKey() const noexcept;
    std::uint64_t byteSize() const noexcept;

    bool verifyArtifact() const;
    Bundle splitArtifact(std::size_t maxPartBytes) const;

    static bool verifyBundle(const Bundle& artifacts, std::string_view manifestKey);
    static std::uint64_t bundleSize(const Bundle& artifacts);

private:
    std::string name_;
    Bytes blob_;
    std::string checksum_;
    std::string manifestKey_;
    std::uint64_t byteSize_;
};

} // namespace gamedev
