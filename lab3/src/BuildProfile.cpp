#include "BuildProfile.h"

#include "AssetRevision.h"
#include "exceptions.h"

#include <algorithm>
#include <type_traits>
#include <utility>

namespace gamedev {
namespace {

void appendField(std::string& data, const std::string& field)
{
    data += std::to_string(field.size());
    data += ':';
    data += field;
}

template <class Set>
void appendSet(std::string& data, const Set& values)
{
    appendField(data, std::to_string(values.size()));
    for (const auto& value : values) {
        if constexpr (std::is_enum_v<typename Set::value_type>) {
            appendField(data, std::to_string(static_cast<int>(value)));
        } else {
            appendField(data, value);
        }
    }
}

} // namespace

BuildProfile::BuildProfile(
    std::string id, PlatformTarget target, OptimizationMode optimization, std::set<std::string> featureFlags,
    CompressionMode compression)
    : id_(std::move(id)),
      target_(std::move(target)),
      optimization_(optimization),
      featureFlags_(std::move(featureFlags)),
      compression_(compression)
{
    if (id_.empty()) {
        throw InvalidBuildProfileError("A build profile requires an ID");
    }
}

const std::string& BuildProfile::id() const noexcept { return id_; }

const PlatformTarget& BuildProfile::target() const noexcept { return target_; }

OptimizationMode BuildProfile::optimization() const noexcept { return optimization_; }

const std::set<std::string>& BuildProfile::featureFlags() const noexcept { return featureFlags_; }

CompressionMode BuildProfile::compression() const noexcept { return compression_; }

void BuildProfile::validateForTarget() const
{
    if (!target_.allowedCompression().contains(compression_) ||
        !target_.supportedOptimizations().contains(optimization_) ||
        !std::ranges::includes(target_.supportedFeatures(), featureFlags_)) {
        throw InvalidBuildProfileError("The platform does not support the selected compression, optimization or features");
    }
}

std::string BuildProfile::makeProfileFingerprint() const
{
    const auto data = serializeParameters();
    return AssetRevision::hashContent(AssetRevision::Bytes(data.begin(), data.end()));
}

std::string BuildProfile::serializeParameters() const
{
    std::string data;
    appendField(data, id_);
    appendField(data, target_.id());
    appendField(data, target_.architecture());
    appendSet(data, target_.supportedFeatures());
    appendSet(data, target_.allowedCompression());
    appendSet(data, target_.supportedOptimizations());
    appendField(data, std::to_string(target_.installationLimitBytes()));
    appendField(data, std::to_string(static_cast<int>(optimization_)));
    appendSet(data, featureFlags_);
    appendField(data, std::to_string(static_cast<int>(compression_)));
    return data;
}

} // namespace gamedev
