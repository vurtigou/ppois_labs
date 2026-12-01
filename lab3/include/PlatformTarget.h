#pragma once

#include <cstdint>
#include <set>
#include <string>

namespace gamedev {

class GameBuild;

enum class OptimizationMode { Debug, Release, Size };
enum class CompressionMode { None, RunLength };

class PlatformTarget {
public:
    PlatformTarget(std::string id,
                   std::string architecture,
                   std::set<std::string> supportedFeatures,
                   std::set<CompressionMode> allowedCompression,
                   std::set<OptimizationMode> supportedOptimizations,
                   std::uint64_t installationLimitBytes);

    const std::string& id() const noexcept;
    const std::string& architecture() const noexcept;
    const std::set<std::string>& supportedFeatures() const noexcept;
    const std::set<CompressionMode>& allowedCompression() const noexcept;
    const std::set<OptimizationMode>& supportedOptimizations() const noexcept;
    std::uint64_t installationLimitBytes() const noexcept;
    bool operator==(const PlatformTarget& other) const;

    void checkInstallability(const GameBuild& build) const;
    std::set<std::string> suggestFeatures(const std::set<std::string>& requestedFeatures) const;

private:
    std::string id_;
    std::string architecture_;
    std::set<std::string> supportedFeatures_;
    std::set<CompressionMode> allowedCompression_;
    std::set<OptimizationMode> supportedOptimizations_;
    std::uint64_t installationLimitBytes_;
};

} // namespace gamedev
