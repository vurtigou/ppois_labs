#pragma once

#include "BuildArtifact.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

class BuildManifest;

class BuildCache {
public:
    using Bundle = std::shared_ptr<const BuildArtifact::Bundle>;

    explicit BuildCache(std::uint64_t maxBytes);

    std::uint64_t maxBytes() const noexcept;
    std::size_t entryCount() const noexcept;
    Bundle reuseArtifacts(const BuildManifest& manifest, std::chrono::sys_seconds now);
    void cacheArtifacts(const BuildManifest& manifest, Bundle artifacts, std::chrono::sys_seconds now);

private:
    using Entries = std::map<std::string, Bundle>;
    using AccessTimes = std::map<std::string, std::chrono::sys_seconds>;

    static std::uint64_t usedBytes(const Entries& entries);
    static void evictUntilFits(Entries& entries, AccessTimes& times, std::uint64_t availableBytes);

    std::uint64_t maxBytes_;
    Entries artifactsByKey_;
    AccessTimes lastUsedAtByKey_;
};

} // namespace gamedev
