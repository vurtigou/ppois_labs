#include "BuildCache.h"

#include "BuildManifest.h"
#include "exceptions.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace gamedev {

BuildCache::BuildCache(std::uint64_t maxBytes) : maxBytes_(maxBytes)
{
}

std::uint64_t BuildCache::maxBytes() const noexcept { return maxBytes_; }

std::size_t BuildCache::entryCount() const noexcept { return artifactsByKey_.size(); }

BuildCache::Bundle BuildCache::reuseArtifacts(const BuildManifest& manifest, std::chrono::sys_seconds now)
{
    const auto key = manifest.calculateBuildKey();
    const auto found = artifactsByKey_.find(key);
    if (found == artifactsByKey_.end()) {
        return nullptr;
    }
    if (!BuildArtifact::verifyBundle(*found->second, key)) {
        lastUsedAtByKey_.erase(key);
        artifactsByKey_.erase(found);
        return nullptr;
    }
    lastUsedAtByKey_.at(key) = now;
    return found->second;
}

void BuildCache::cacheArtifacts(const BuildManifest& manifest, Bundle artifacts, std::chrono::sys_seconds now)
{
    const auto key = manifest.calculateBuildKey();
    if (!artifacts || !BuildArtifact::verifyBundle(*artifacts, key)) {
        throw BuildIntegrityError("Only an intact bundle for this manifest can enter the build cache");
    }
    const auto bytes = BuildArtifact::bundleSize(*artifacts);
    if (maxBytes_ == 0 || bytes > maxBytes_) {
        return;
    }

    auto proposed = artifactsByKey_;
    auto access = lastUsedAtByKey_;
    proposed.erase(key);
    access.erase(key);
    evictUntilFits(proposed, access, maxBytes_ - bytes);
    proposed.emplace(key, std::move(artifacts));
    access.emplace(key, now);
    artifactsByKey_.swap(proposed);
    lastUsedAtByKey_.swap(access);
}

std::uint64_t BuildCache::usedBytes(const Entries& entries)
{
    std::uint64_t bytes = 0;
    for (const auto& entry : entries) {
        const auto size = BuildArtifact::bundleSize(*entry.second);
        if (size > std::numeric_limits<std::uint64_t>::max() - bytes) {
            throw BuildIntegrityError("The build cache exceeds the supported size range");
        }
        bytes += size;
    }
    return bytes;
}

void BuildCache::evictUntilFits(Entries& entries, AccessTimes& times, std::uint64_t availableBytes)
{
    auto used = usedBytes(entries);
    while (used > availableBytes) {
        const auto leastRecent = std::ranges::min_element(times, {}, [](const auto& entry) { return entry.second; });
        const auto evicted = entries.find(leastRecent->first);
        used -= BuildArtifact::bundleSize(*evicted->second);
        entries.erase(evicted);
        times.erase(leastRecent);
    }
}

} // namespace gamedev
