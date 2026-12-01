#pragma once

#include "BuildArtifact.h"
#include "BuildManifest.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

class GameBuild {
public:
    struct FileSize {
        std::uint64_t previousBytes;
        std::uint64_t currentBytes;
    };

    struct SizeDifference {
        std::map<std::string, FileSize> corresponding;
        std::map<std::string, std::uint64_t> added;
        std::map<std::string, std::uint64_t> removed;
    };

    GameBuild(std::string id, std::string projectId, int buildNumber, BuildManifest manifest,
              std::shared_ptr<const BuildArtifact::Bundle> artifacts, std::chrono::sys_seconds builtAt);

    const std::string& id() const noexcept;
    const std::string& projectId() const noexcept;
    int buildNumber() const noexcept;
    const BuildManifest& manifest() const noexcept;
    const BuildArtifact::Bundle& artifacts() const noexcept;
    std::chrono::sys_seconds builtAt() const noexcept;

    bool verifyBuildIntegrity() const;
    SizeDifference compareBuildSize(const GameBuild& previous) const;

private:
    std::string id_;
    std::string projectId_;
    int buildNumber_;
    BuildManifest manifest_;
    std::shared_ptr<const BuildArtifact::Bundle> artifacts_;
    std::chrono::sys_seconds builtAt_;
};

} // namespace gamedev
