#include "GameBuild.h"

#include "exceptions.h"

#include <utility>

namespace gamedev {
namespace {

std::map<std::string, std::uint64_t> artifactSizes(const BuildArtifact::Bundle& artifacts)
{
    std::map<std::string, std::uint64_t> sizes;
    for (const auto& artifact : artifacts) {
        if (!sizes.emplace(artifact.name(), artifact.byteSize()).second) {
            throw BuildIntegrityError("Artifact names must be unique before comparing build sizes");
        }
    }
    return sizes;
}

} // namespace

GameBuild::GameBuild(std::string id, std::string projectId, int buildNumber, BuildManifest manifest,
                      std::shared_ptr<const BuildArtifact::Bundle> artifacts, std::chrono::sys_seconds builtAt)
    : id_(std::move(id)),
      projectId_(std::move(projectId)),
      buildNumber_(buildNumber),
      manifest_(std::move(manifest)),
      artifacts_(std::move(artifacts)),
      builtAt_(builtAt)
{
    if (id_.empty() || projectId_ != manifest_.projectId() || buildNumber_ <= 0 || !artifacts_) {
        throw BuildIntegrityError("A build requires a matching project, an ID, a positive number and an artifact bundle");
    }
}

const std::string& GameBuild::id() const noexcept { return id_; }

const std::string& GameBuild::projectId() const noexcept { return projectId_; }

int GameBuild::buildNumber() const noexcept { return buildNumber_; }

const BuildManifest& GameBuild::manifest() const noexcept { return manifest_; }

const BuildArtifact::Bundle& GameBuild::artifacts() const noexcept { return *artifacts_; }

std::chrono::sys_seconds GameBuild::builtAt() const noexcept { return builtAt_; }

bool GameBuild::verifyBuildIntegrity() const
{
    return manifest_.verifySnapshot() && BuildArtifact::verifyBundle(*artifacts_, manifest_.calculateBuildKey());
}

GameBuild::SizeDifference GameBuild::compareBuildSize(const GameBuild& previous) const
{
    if (projectId_ != previous.projectId_) {
        throw ProjectConflictError("Only builds from the same project can be compared");
    }
    const auto previousSizes = artifactSizes(previous.artifacts());
    const auto currentSizes = artifactSizes(artifacts());
    SizeDifference result;
    for (const auto& [name, bytes] : currentSizes) {
        const auto before = previousSizes.find(name);
        if (before == previousSizes.end()) {
            result.added.emplace(name, bytes);
        } else {
            result.corresponding.emplace(name, FileSize{before->second, bytes});
        }
    }
    for (const auto& [name, bytes] : previousSizes) {
        if (!currentSizes.contains(name)) {
            result.removed.emplace(name, bytes);
        }
    }
    return result;
}

} // namespace gamedev
