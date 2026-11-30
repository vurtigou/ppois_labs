#include "SpawnPoint.h"

#include "EnemyArchetype.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace gamedev {

SpawnPoint::SpawnPoint(
    std::string id, double xMeters, double yMeters, EnemyKind enemyKind, int maxAlive, int cooldownSeconds)
    : id_(std::move(id)),
      xMeters_(xMeters),
      yMeters_(yMeters),
      enemyKind_(enemyKind),
      maxAlive_(maxAlive),
      cooldownSeconds_(cooldownSeconds)
{
    if (id_.empty() || !std::isfinite(xMeters_) || !std::isfinite(yMeters_) || maxAlive_ <= 0 || cooldownSeconds_ < 0) {
        throw SpawnCapacityError("A spawn point requires valid coordinates, capacity and cooldown");
    }
}

const std::string& SpawnPoint::id() const noexcept { return id_; }

double SpawnPoint::xMeters() const noexcept { return xMeters_; }

double SpawnPoint::yMeters() const noexcept { return yMeters_; }

EnemyKind SpawnPoint::enemyKind() const noexcept { return enemyKind_; }

int SpawnPoint::maxAlive() const noexcept { return maxAlive_; }

int SpawnPoint::cooldownSeconds() const noexcept { return cooldownSeconds_; }

int SpawnPoint::availableSlots(Second nowSeconds) const noexcept
{
    const auto active = std::ranges::count_if(occupiedUntil_, [nowSeconds](Second end) { return end > nowSeconds; });
    return maxAlive_ - static_cast<int>(active);
}

void SpawnPoint::reserveSpawns(const EnemyArchetype& archetype, int count, Second nowSeconds, Second occupiedSeconds)
{
    reserveSlots(archetype, count, nowSeconds, occupiedSeconds, 0);
}

SpawnPoint::Second SpawnPoint::nextAvailableSecond(int count, Second nowSeconds) const
{
    if (count <= 0 || count > maxAlive_ || nowSeconds < lastReservationSecond_) {
        throw SpawnCapacityError("The requested slots or time are outside the available range");
    }
    const auto deficit = count - availableSlots(nowSeconds);
    if (deficit <= 0) {
        return nowSeconds;
    }

    auto ending = occupiedUntil_;
    std::erase_if(ending, [nowSeconds](Second end) { return end <= nowSeconds; });
    const auto release = ending.begin() + (deficit - 1);
    std::nth_element(ending.begin(), release, ending.end());
    return *release;
}

void SpawnPoint::reserveSlots(const EnemyArchetype& archetype, int count, Second now, Second firstDefeat, Second interval)
{
    if (archetype.kind() != enemyKind_ || now < lastReservationSecond_ || firstDefeat <= 0 ||
        count <= 0 || count > availableSlots(now)) {
        throw SpawnCapacityError("The enemy type, duration or spawn capacity does not allow this reservation");
    }
    const auto timeLeft = std::numeric_limits<Second>::max() - now - cooldownSeconds_;
    if (firstDefeat > timeLeft || (count > 1 && interval > (timeLeft - firstDefeat) / (count - 1))) {
        throw SpawnCapacityError("The spawn release time exceeds the supported range");
    }

    auto modeled = occupiedUntil_;
    std::erase_if(modeled, [now](Second end) { return end <= now; });
    modeled.reserve(modeled.size() + static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        modeled.push_back(now + firstDefeat + interval * index + cooldownSeconds_);
    }
    occupiedUntil_.swap(modeled);
    lastReservationSecond_ = now;
}

void SpawnPoint::resetReservations() noexcept
{
    occupiedUntil_.clear();
    lastReservationSecond_ = 0;
}

} // namespace gamedev
