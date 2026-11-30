#include "ZoneConnection.h"

#include "LevelZone.h"
#include "exceptions.h"

#include <cmath>
#include <utility>

namespace gamedev {

ZoneConnection::ZoneConnection(std::shared_ptr<const LevelZone> source,
                               std::shared_ptr<const LevelZone> destination,
                               double travelMinutes,
                               std::optional<std::string> requiredFlag)
    : source_(std::move(source)),
      destination_(std::move(destination)),
      travelMinutes_(travelMinutes),
      requiredFlag_(std::move(requiredFlag))
{
    if (!source_ || !destination_ || !std::isfinite(travelMinutes_) || travelMinutes_ <= 0.0 ||
        (requiredFlag_ && requiredFlag_->empty())) {
        throw UnreachableZoneError("A connection requires valid zones, a positive duration and a valid flag");
    }
}

const LevelZone& ZoneConnection::source() const noexcept { return *source_; }

const LevelZone& ZoneConnection::destination() const noexcept { return *destination_; }

double ZoneConnection::travelMinutes() const noexcept { return travelMinutes_; }

const std::optional<std::string>& ZoneConnection::requiredFlag() const noexcept { return requiredFlag_; }

bool ZoneConnection::allowsTraversal(const std::set<std::string>& flags) const
{
    return !requiredFlag_ || flags.contains(*requiredFlag_);
}

double ZoneConnection::arrivalMinute(double departureMinute, const std::set<std::string>& flags) const
{
    const auto arrival = departureMinute + travelMinutes_;
    if (!allowsTraversal(flags) || !std::isfinite(departureMinute) || departureMinute < 0.0 || !std::isfinite(arrival)) {
        throw UnreachableZoneError("The connection is closed or its travel time cannot be calculated");
    }
    return arrival;
}

} // namespace gamedev
