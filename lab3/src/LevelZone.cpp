#include "LevelZone.h"

#include "Encounter.h"
#include "EnemyArchetype.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>

namespace gamedev {
namespace {

constexpr long double squareMetersPerSpawnSlot = 1.0L;

} // namespace

LevelZone::LevelZone(std::string id, std::string name, double widthMeters, double heightMeters)
    : id_(std::move(id)), name_(std::move(name)), widthMeters_(widthMeters), heightMeters_(heightMeters)
{
    if (id_.empty() || name_.empty() || !std::isfinite(widthMeters_) || !std::isfinite(heightMeters_) ||
        widthMeters_ <= 0.0 || heightMeters_ <= 0.0) {
        throw SpawnCapacityError("A level zone requires a valid identity and positive finite dimensions");
    }
}

LevelZone::LevelZone(const LevelZone& other) = default;

const std::string& LevelZone::id() const noexcept { return id_; }

const std::string& LevelZone::name() const noexcept { return name_; }

double LevelZone::widthMeters() const noexcept { return widthMeters_; }

double LevelZone::heightMeters() const noexcept { return heightMeters_; }

const std::vector<SpawnPoint>& LevelZone::spawnPoints() const noexcept { return spawnPoints_; }

const std::vector<std::shared_ptr<const Encounter>>& LevelZone::encounters() const noexcept { return encounters_; }

void LevelZone::registerEncounter(std::shared_ptr<const Encounter> encounter)
{
    if (!encounter || std::ranges::any_of(encounters_, [&](const auto& existing) { return existing->id() == encounter->id(); })) {
        throw ProjectConflictError("A zone requires a distinct encounter ID");
    }
    encounters_.push_back(std::move(encounter));
}

void LevelZone::placeSpawnPoint(SpawnPoint point)
{
    if (point.xMeters() < 0.0 || point.xMeters() >= widthMeters_ ||
        point.yMeters() < 0.0 || point.yMeters() >= heightMeters_) {
        throw SpawnCapacityError("The spawn point is outside the zone");
    }
    auto totalSlots = static_cast<long double>(point.maxAlive());
    for (const auto& existing : spawnPoints_) {
        if (existing.id() == point.id() || (existing.xMeters() == point.xMeters() && existing.yMeters() == point.yMeters())) {
            throw SpawnCapacityError("A spawn point with that ID or position already exists in this zone");
        }
        totalSlots += existing.maxAlive();
    }
    if (totalSlots * squareMetersPerSpawnSlot > static_cast<long double>(widthMeters_) * heightMeters_) {
        throw SpawnCapacityError("The total spawn capacity exceeds the usable area of the zone");
    }
    spawnPoints_.push_back(std::move(point));
}

void LevelZone::validateSpawnCapacity() const
{
    std::map<EnemyKind, std::int64_t> slotsByKind;
    for (const auto& point : spawnPoints_) {
        slotsByKind[point.enemyKind()] += point.maxAlive();
    }

    for (const auto& encounter : encounters_) {
        if (!encounter->singleWave()) {
            continue;
        }
        auto remaining = slotsByKind;
        for (const auto& [enemy, count] : encounter->enemyCounts()) {
            auto& slots = remaining[enemy->kind()];
            slots -= count;
            if (slots < 0) {
                throw SpawnCapacityError("A single-wave encounter exceeds the compatible spawn slots: " + encounter->id());
            }
        }
    }
}

} // namespace gamedev
