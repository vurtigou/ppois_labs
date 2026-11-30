#pragma once

#include <memory>
#include <optional>
#include <set>
#include <string>

namespace gamedev {

class LevelZone;

class ZoneConnection {
public:
    ZoneConnection(std::shared_ptr<const LevelZone> source,
                   std::shared_ptr<const LevelZone> destination,
                   double travelMinutes,
                   std::optional<std::string> requiredFlag = std::nullopt);

    const LevelZone& source() const noexcept;
    const LevelZone& destination() const noexcept;
    double travelMinutes() const noexcept;
    const std::optional<std::string>& requiredFlag() const noexcept;

    bool allowsTraversal(const std::set<std::string>& flags) const;
    double arrivalMinute(double departureMinute, const std::set<std::string>& flags) const;

private:
    std::shared_ptr<const LevelZone> source_;
    std::shared_ptr<const LevelZone> destination_;
    double travelMinutes_;
    std::optional<std::string> requiredFlag_;
};

} // namespace gamedev
