#include "GameDesign.h"

#include "Encounter.h"
#include "LevelZone.h"
#include "exceptions.h"

#include <cmath>
#include <limits>
#include <utility>

namespace gamedev {
namespace {

constexpr double secondsPerMinute = 60.0;
using EncounterLocations = std::map<std::string, const Encounter*>;

double estimateEncounters(const GameLevel& level, double difficulty, double damage, EncounterLocations& seen)
{
    double seconds = 0.0;
    for (const auto& zoneEntry : level.zones()) {
        const auto& zone = *zoneEntry.second;
        for (const auto& encounter : zone.encounters()) {
            if (!encounter->mandatory()) {
                continue;
            }
            const auto [previous, inserted] = seen.try_emplace(encounter->id(), encounter.get());
            if (inserted) {
                seconds += encounter->estimateDuration(zone, difficulty, damage);
            } else if (previous->second != encounter.get()) {
                throw ProjectConflictError("Distinct mandatory encounters use the same ID: " + encounter->id());
            }
        }
    }
    return seconds;
}

} // namespace

GameDesign::GameDesign(std::string projectId) : projectId_(std::move(projectId))
{
    if (projectId_.empty()) {
        throw ProjectConflictError("A game design requires a project ID");
    }
}

const std::string& GameDesign::projectId() const noexcept { return projectId_; }

int GameDesign::version() const noexcept { return version_; }

const std::map<std::string, GameLevel>& GameDesign::levels() const noexcept { return levels_; }

const std::map<std::string, Quest>& GameDesign::quests() const noexcept { return quests_; }

const std::optional<std::string>& GameDesign::startingLevelId() const noexcept { return startingLevelId_; }

const std::vector<std::string>& GameDesign::levelOrder() const noexcept { return levelOrder_; }

const std::set<std::string>& GameDesign::designFlags() const noexcept { return designFlags_; }

GameLevel& GameDesign::registerLevel(GameLevel&& level)
{
    const auto id = level.id();
    if (id.empty()) {
        throw ProjectConflictError("A level must have an ID before registration");
    }
    const auto [entry, inserted] = levels_.try_emplace(id, std::move(level));
    if (!inserted) {
        throw ProjectConflictError("The design already contains a level with that ID");
    }
    return entry->second;
}

const Quest& GameDesign::registerQuest(Quest quest)
{
    const auto id = quest.id();
    const auto [entry, inserted] = quests_.try_emplace(id, std::move(quest));
    if (!inserted) {
        throw ProjectConflictError("The design already contains a quest with that ID");
    }
    return entry->second;
}

void GameDesign::setStartingLevel(std::string levelId)
{
    if (!levels_.contains(levelId)) {
        throw UnreachableZoneError("The starting level is not registered in this game design");
    }
    startingLevelId_ = std::move(levelId);
}

void GameDesign::setLevelOrder(std::vector<std::string> order)
{
    std::set<std::string> seen;
    for (const auto& levelId : order) {
        if (!levels_.contains(levelId) || !seen.insert(levelId).second) {
            throw ProjectConflictError("The campaign order requires known and distinct level IDs");
        }
    }
    levelOrder_ = std::move(order);
}

void GameDesign::setDesignFlags(std::set<std::string> flags)
{
    if (flags.contains("")) {
        throw UnreachableZoneError("A design flag cannot have an empty name");
    }
    designFlags_ = std::move(flags);
}

void GameDesign::advanceVersion()
{
    if (version_ == std::numeric_limits<int>::max()) {
        throw ProjectConflictError("The game design version cannot be incremented further");
    }
    ++version_;
}

void GameDesign::validatePlayableDesign() const
{
    validateLevelOrder();
    for (const auto& item : levels_) {
        const auto& level = item.second;
        level.shortestRoute(level.entryZoneId(), level.exitZoneId(), designFlags_);
    }
    validateQuestZones();
}

double GameDesign::estimateCampaignMinutes(double difficulty, double playerDamagePerSecond) const
{
    if (!std::isfinite(difficulty) || difficulty <= 0.0 || !std::isfinite(playerDamagePerSecond) || playerDamagePerSecond <= 0.0) {
        throw SpawnCapacityError("Campaign estimates require positive finite difficulty and damage per second");
    }
    validateLevelOrder();
    EncounterLocations seen;
    double minutes = 0.0;
    for (const auto& levelId : levelOrder_) {
        const auto& level = levels_.at(levelId);
        if (level.mandatory()) {
            minutes += level.shortestRoute(level.entryZoneId(), level.exitZoneId(), designFlags_).travelMinutes;
        }
        minutes += estimateEncounters(level, difficulty, playerDamagePerSecond, seen) / secondsPerMinute;
    }
    if (!std::isfinite(minutes)) {
        throw UnreachableZoneError("The campaign travel time exceeds the supported range");
    }
    return minutes;
}

void GameDesign::validateLevelOrder() const
{
    if (!startingLevelId_ || levelOrder_.empty() || *startingLevelId_ != levelOrder_.front()) {
        throw UnreachableZoneError("The campaign order must start with the configured starting level");
    }
    const std::set<std::string> included(levelOrder_.begin(), levelOrder_.end());
    for (const auto& [id, level] : levels_) {
        if (level.mandatory() && !included.contains(id)) {
            throw UnreachableZoneError("The campaign order omits the mandatory level " + id);
        }
    }
}

void GameDesign::validateQuestZones() const
{
    std::set<const LevelZone*> known;
    for (const auto& level : levels_) {
        for (const auto& zone : level.second.zones()) {
            known.insert(zone.second.get());
        }
    }
    for (const auto& [questId, quest] : quests_) {
        quest.orderObjectives();
        for (const auto& objective : quest.objectives()) {
            if (!known.contains(&objective.second.zone())) {
                throw UnreachableZoneError("Quest " + questId + " refers to a zone outside its game design");
            }
        }
    }
}

} // namespace gamedev
