#include "BuildArtifact.h"

#include "exceptions.h"

#include <algorithm>
#include <limits>
#include <set>
#include <span>
#include <utility>

namespace gamedev {

BuildArtifact::BuildArtifact(std::string name, Bytes blob, std::string manifestKey)
    : name_(std::move(name)),
      blob_(std::move(blob)),
      checksum_(AssetRevision::hashContent(blob_)),
      manifestKey_(std::move(manifestKey)),
      byteSize_(blob_.size())
{
}

BuildArtifact::BuildArtifact(std::string name, Bytes blob, std::string checksum, std::string manifestKey, std::uint64_t byteSize)
    : name_(std::move(name)),
      blob_(std::move(blob)),
      checksum_(std::move(checksum)),
      manifestKey_(std::move(manifestKey)),
      byteSize_(byteSize)
{
}

const std::string& BuildArtifact::name() const noexcept { return name_; }

const BuildArtifact::Bytes& BuildArtifact::blob() const noexcept { return blob_; }

const std::string& BuildArtifact::checksum() const noexcept { return checksum_; }

const std::string& BuildArtifact::manifestKey() const noexcept { return manifestKey_; }

std::uint64_t BuildArtifact::byteSize() const noexcept { return byteSize_; }

bool BuildArtifact::verifyArtifact() const
{
    return !name_.empty() && !manifestKey_.empty() && byteSize_ == blob_.size() && checksum_ == AssetRevision::hashContent(blob_);
}

BuildArtifact::Bundle BuildArtifact::splitArtifact(std::size_t maxPartBytes) const
{
    if (maxPartBytes == 0 || !verifyArtifact()) {
        throw BuildIntegrityError("Splitting requires an intact artifact and a positive part size");
    }
    Bundle parts;
    const std::span<const std::uint8_t> data(blob_);
    if (data.empty()) {
        parts.emplace_back(name_ + ".part.1", Bytes{}, manifestKey_);
    }
    for (std::size_t offset = 0; offset < data.size();) {
        const auto part = data.subspan(offset, std::min(maxPartBytes, data.size() - offset));
        parts.emplace_back(name_ + ".part." + std::to_string(parts.size() + 1), Bytes(part.begin(), part.end()), manifestKey_);
        offset += part.size();
    }
    return parts;
}

bool BuildArtifact::verifyBundle(const Bundle& artifacts, std::string_view manifestKey)
{
    std::set<std::string_view> names;
    return !artifacts.empty() && std::ranges::all_of(artifacts, [&](const BuildArtifact& artifact) {
        return artifact.manifestKey() == manifestKey && names.insert(artifact.name()).second && artifact.verifyArtifact();
    });
}

std::uint64_t BuildArtifact::bundleSize(const Bundle& artifacts)
{
    std::uint64_t total = 0;
    for (const auto& artifact : artifacts) {
        if (artifact.byteSize() > std::numeric_limits<std::uint64_t>::max() - total) {
            throw BuildIntegrityError("The artifact bundle exceeds the supported size range");
        }
        total += artifact.byteSize();
    }
    return total;
}

} // namespace gamedev
