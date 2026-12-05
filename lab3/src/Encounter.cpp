#include "Encounter.h"

#include "EnemyArchetype.h"
#include "LevelZone.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>

namespace gamedev {
namespace {

constexpr double planningDamagePerSecond = 10.0;

} // namespace

Encounter::Encounter(
    std::string id, EnemyCounts enemyCounts, int timeLimitSeconds, int threatBudget, bool mandatory, bool singleWave)
    : id_(std::move(id)),
      enemyCounts_(std::move(enemyCounts)),
      timeLimitSeconds_(timeLimitSeconds),
      threatBudget_(threatBudget),
      mandatory_(mandatory),
      singleWave_(singleWave)
{
    if (id_.empty() || enemyCounts_.empty() || timeLimitSeconds_ <= 0 || threatBudget_ < 0) {
        throw SpawnCapacityError("An encounter requires an ID, a composition and valid time and threat limits");
    }
    std::set<std::string> archetypeIds;
    for (const auto& [enemy, count] : enemyCounts_) {
        if (!enemy || count <= 0 || !archetypeIds.insert(enemy->id()).second) {
            throw SpawnCapacityError("Encounter enemy groups require distinct archetypes and positive counts");
        }
    }
}

const std::string& Encounter::id() const noexcept { return id_; }

const Encounter::EnemyCounts& Encounter::enemyCounts() const noexcept { return enemyCounts_; }

int Encounter::timeLimitSeconds() const noexcept { return timeLimitSeconds_; }

int Encounter::threatBudget() const noexcept { return threatBudget_; }

bool Encounter::mandatory() const noexcept { return mandatory_; }

bool Encounter::singleWave() const noexcept { return singleWave_; }

std::vector<Encounter::SpawnBatch> Encounter::planWaves(const LevelZone& zone, double difficulty) const
{
    return scheduleWaves(zone, difficulty, planningDamagePerSecond);
}

std::int64_t Encounter::verifyThreatBudget(double difficulty) const
{
    std::int64_t threat = 0;
    for (const auto& [enemy, count] : enemyCounts_) {
        threat += static_cast<std::int64_t>(enemy->statsAtDifficulty(difficulty).contactDamage) * count;
        if (threat > threatBudget_) {
            throw SpawnCapacityError("Encounter threat exceeds the configured budget: " + id_);
        }
    }
    return threat;
}

double Encounter::estimateDuration(const LevelZone& zone, double difficulty, double playerDamagePerSecond) const
{
    const auto batches = scheduleWaves(zone, difficulty, playerDamagePerSecond);
    return static_cast<double>(batches.back().lastDefeatSecond);
}

std::vector<Encounter::Group> Encounter::prepareGroups(double difficulty, double playerDamagePerSecond) const
{
    std::vector<Group> groups;
    for (const auto& [enemy, count] : enemyCounts_) {
        const auto seconds = std::ceil(enemy->estimateDefeatSeconds(playerDamagePerSecond, difficulty));
        if (!std::isfinite(seconds) || seconds > timeLimitSeconds_) {
            throw SpawnCapacityError("The player cannot defeat an enemy before the encounter limit: " + id_);
        }
        groups.push_back({enemy.get(), count, std::max(SpawnPoint::Second{1}, static_cast<SpawnPoint::Second>(seconds))});
    }
    std::ranges::sort(groups, {}, [](const Group& group) -> const std::string& { return group.enemy->id(); });
    return groups;
}

std::vector<Encounter::SpawnBatch> Encounter::scheduleWaves(
    const LevelZone& zone, double difficulty, double playerDamagePerSecond) const
{
    auto groups = prepareGroups(difficulty, playerDamagePerSecond);
    auto points = zone.spawnPoints();
    std::ranges::sort(points, {}, &SpawnPoint::id);
    for (auto& point : points) {
        point.resetReservations();
    }

    std::vector<SpawnBatch> result;
    SpawnPoint::Second second = 0;
    SpawnPoint::Second finish = 0;
    while (true) {
        for (auto& group : groups) {
            scheduleGroup(group, points, second, finish, result);
        }
        if (std::ranges::all_of(groups, [](const Group& group) { return group.remaining == 0; })) {
            return result;
        }
        if (singleWave_) {
            throw SpawnCapacityError("All enemies must fit in a single wave: " + id_);
        }
        second = nextWaveSecond(groups, points, second);
    }
}

void Encounter::scheduleGroup(Group& group,
                              std::vector<SpawnPoint>& points,
                              SpawnPoint::Second second,
                              SpawnPoint::Second& combatFinish,
                              std::vector<SpawnBatch>& batches) const
{
    for (auto& point : points) {
        if (group.remaining == 0 || point.enemyKind() != group.enemy->kind()) {
            continue;
        }
        const auto count = std::min(group.remaining, point.availableSlots(second));
        if (count == 0) {
            continue;
        }
        const auto combatStart = std::max(second, combatFinish);
        const auto finish = combatStart + group.defeatSeconds * count;
        if (finish > timeLimitSeconds_) {
            throw SpawnCapacityError("The encounter cannot finish within its time limit: " + id_);
        }

        point.reserveSlots(*group.enemy, count, second, combatStart - second + group.defeatSeconds, group.defeatSeconds);
        batches.push_back({point.id(), group.enemy->id(), count, second, finish});
        combatFinish = finish;
        group.remaining -= count;
    }
}

SpawnPoint::Second Encounter::nextWaveSecond(
    const std::vector<Group>& groups, const std::vector<SpawnPoint>& points, SpawnPoint::Second second) const
{
    auto next = std::numeric_limits<SpawnPoint::Second>::max();
    for (const auto& group : groups) {
        if (group.remaining == 0) {
            continue;
        }
        for (const auto& point : points) {
            if (point.enemyKind() == group.enemy->kind()) {
                next = std::min(next, point.nextAvailableSecond(1, second));
            }
        }
    }
    if (next <= second || next >= timeLimitSeconds_) {
        throw SpawnCapacityError("No compatible spawn slots are available before the encounter limit: " + id_);
    }
    return next;
}

} // namespace gamedev
