#pragma once

#include "PlatformTarget.h"

#include <set>
#include <string>

namespace gamedev {

class BuildProfile {
public:
    BuildProfile(std::string id,
                 PlatformTarget target,
                 OptimizationMode optimization,
                 std::set<std::string> featureFlags,
                 CompressionMode compression);

    const std::string& id() const noexcept;
    const PlatformTarget& target() const noexcept;
    OptimizationMode optimization() const noexcept;
    const std::set<std::string>& featureFlags() const noexcept;
    CompressionMode compression() const noexcept;

    void validateForTarget() const;
    std::string makeProfileFingerprint() const;

private:
    friend class BuildManifest;

    std::string serializeParameters() const;

    std::string id_;
    PlatformTarget target_;
    OptimizationMode optimization_;
    std::set<std::string> featureFlags_;
    CompressionMode compression_;
};

} // namespace gamedev
