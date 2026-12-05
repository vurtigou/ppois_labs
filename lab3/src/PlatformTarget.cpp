#include "PlatformTarget.h"

#include "GameBuild.h"
#include "exceptions.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace gamedev {

PlatformTarget::PlatformTarget(
    std::string id, std::string architecture, std::set<std::string> supportedFeatures,
    std::set<CompressionMode> allowedCompression, std::set<OptimizationMode> supportedOptimizations,
    std::uint64_t installationLimitBytes)
    : id_(std::move(id)),
      architecture_(std::move(architecture)),
      supportedFeatures_(std::move(supportedFeatures)),
      allowedCompression_(std::move(allowedCompression)),
      supportedOptimizations_(std::move(supportedOptimizations)),
      installationLimitBytes_(installationLimitBytes)
{
    const auto validCompression = [](CompressionMode mode) {
        return mode == CompressionMode::None || mode == CompressionMode::RunLength;
    };
    const auto validOptimization = [](OptimizationMode mode) {
        return mode == OptimizationMode::Debug || mode == OptimizationMode::Release || mode == OptimizationMode::Size;
    };
    if (id_.empty() || architecture_.empty() || supportedFeatures_.contains("") ||
        !std::ranges::all_of(allowedCompression_, validCompression) ||
        !std::ranges::all_of(supportedOptimizations_, validOptimization)) {
        throw InvalidBuildProfileError("A platform requires an ID, an architecture and valid feature names");
    }
}

const std::string& PlatformTarget::id() const noexcept { return id_; }

const std::string& PlatformTarget::architecture() const noexcept { return architecture_; }

const std::set<std::string>& PlatformTarget::supportedFeatures() const noexcept { return supportedFeatures_; }

const std::set<CompressionMode>& PlatformTarget::allowedCompression() const noexcept { return allowedCompression_; }

const std::set<OptimizationMode>& PlatformTarget::supportedOptimizations() const noexcept { return supportedOptimizations_; }

std::uint64_t PlatformTarget::installationLimitBytes() const noexcept { return installationLimitBytes_; }

bool PlatformTarget::operator==(const PlatformTarget& other) const = default;

void PlatformTarget::checkInstallability(const GameBuild& build) const
{
    const auto& profile = build.manifest().profile();
    if (profile.target() != *this) {
        throw InvalidBuildProfileError("The build profile targets a different platform");
    }
    profile.validateForTarget();
    if (BuildArtifact::bundleSize(build.artifacts()) > installationLimitBytes_) {
        throw CapacityExceededError("The platform installation size limit is exceeded");
    }
}

std::set<std::string> PlatformTarget::suggestFeatures(const std::set<std::string>& requestedFeatures) const
{
    std::set<std::string> supported;
    std::ranges::set_intersection(supportedFeatures_, requestedFeatures, std::inserter(supported, supported.end()));
    return supported;
}

} // namespace gamedev
