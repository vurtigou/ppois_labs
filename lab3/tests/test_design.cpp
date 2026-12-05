#include "Encounter.h"
#include "EnemyArchetype.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "Scene.h"
#include "exceptions.h"

#include "TestSupport.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>

using namespace gamedev;

using lab3test::expectError;

namespace {

} // namespace

void testDesign()
{
    const auto scene = std::make_shared<Scene>("test-scene", "Test scene", 8, 10.0, 10.0);
    GameStudio studio("studio", "Studio");
    auto& project = studio.openProject("lighthouse", "Lighthouse", GameProject::Limits{});
    auto& design = project.design();
    CHECK(design.projectId() == project.id() && design.version() == 1);
    expectError<UnreachableZoneError>([&] { design.validatePlayableDesign(); });

    GameLevel first("first", "Approach", scene, "beach", "tower", true);
    const auto beach = first.registerZone(LevelZone("beach", "Beach", 5.0, 5.0));
    const auto workshop = first.registerZone(LevelZone("workshop", "Workshop", 5.0, 5.0));
    const auto tower = first.registerZone(LevelZone("tower", "Tower", 5.0, 5.0));
    first.registerZone(LevelZone("secret", "Secret", 3.0, 3.0));
    first.connectZones(*beach, *workshop, 2.0);
    first.connectZones(*workshop, *tower, 4.0);
    first.connectZones(*beach, *tower, 3.0, "bridge_open");
    expectError<ProjectConflictError>([&] { first.connectZones(*beach, *tower, 9.0); });
    expectError<UnreachableZoneError>([&] { first.connectZones(*tower, *beach, 0.0); });
    expectError<ProjectConflictError>([&] { first.registerZone(LevelZone("beach", "Duplicate", 1, 1)); });
    expectError<UnreachableZoneError>([&] { first.shortestRoute("tower", "beach", {}); });
    const auto closed = first.shortestRoute("beach", "tower", {});
    CHECK((closed.zoneIds == std::vector<std::string>{"beach", "workshop", "tower"}));
    CHECK(closed.travelMinutes == 6.0);
    const auto open = first.shortestRoute("beach", "tower", {"bridge_open"});
    CHECK(open.travelMinutes == 3.0 && open.zoneIds.size() == 2);
    CHECK(first.shortestRoute("tower", "tower", {}).travelMinutes == 0.0);
    CHECK((first.findUnreachableZones({}) == std::vector<std::string>{"secret"}));
    CHECK(first.findCriticalConnections({}).size() == 2);
    CHECK(first.findCriticalConnections({"bridge_open"}).empty());
    CHECK(first.connections().back().arrivalMinute(2.0, {"bridge_open"}) == 5.0);
    expectError<UnreachableZoneError>([&] { first.connections().back().arrivalMinute(2.0, {}); });

    const auto enemy = std::make_shared<EnemyArchetype>("guard", "Guard", EnemyKind::Melee, 20, 2, 0.5);
    const auto flying = std::make_shared<EnemyArchetype>("bird", "Bird", EnemyKind::Flying, 20, 1, 0.0);
    CHECK(enemy->statsAtDifficulty(2.0).health == 30 && enemy->statsAtDifficulty(2.0).contactDamage == 3);
    CHECK(enemy->estimateDefeatSeconds(10.0, 1.0) == 2.0);
    expectError<SpawnCapacityError>([&] { enemy->estimateDefeatSeconds(0.0, 1.0); });
    expectError<SpawnCapacityError>([&] {
        enemy->estimateDefeatSeconds(std::numeric_limits<double>::denorm_min(), 1.0);
    });

    SpawnPoint point("runtime", 1.0, 1.0, EnemyKind::Melee, 2, 3);
    point.reserveSpawns(*enemy, 1, 0, 5);
    CHECK(point.nextAvailableSecond(1, 1) == 1);
    CHECK(point.nextAvailableSecond(2, 1) == 8);
    point.reserveSpawns(*enemy, 1, 1, 7);
    CHECK(point.nextAvailableSecond(2, 3) == 11);
    expectError<SpawnCapacityError>([&] { point.reserveSpawns(*flying, 1, 8, 1); });
    expectError<SpawnCapacityError>([&] { point.reserveSpawns(*enemy, 2, 1, 1); });
    CHECK(point.nextAvailableSecond(2, 3) == 11);
    expectError<SpawnCapacityError>([&] { point.nextAvailableSecond(3, 0); });
    expectError<SpawnCapacityError>([&] { point.reserveSpawns(*enemy, 1, std::numeric_limits<SpawnPoint::Second>::max(), 1); });

    workshop->placeSpawnPoint(SpawnPoint("spawner", 1, 1, EnemyKind::Melee, 1, 2));
    expectError<SpawnCapacityError>([&] { workshop->placeSpawnPoint(SpawnPoint("outside", 5, 1, EnemyKind::Melee, 1, 0)); });
    expectError<SpawnCapacityError>([&] { workshop->placeSpawnPoint(SpawnPoint("overlap", 1, 1, EnemyKind::Melee, 1, 0)); });
    expectError<SpawnCapacityError>([&] { workshop->placeSpawnPoint(SpawnPoint("excess", 2, 1, EnemyKind::Melee, 25, 0)); });
    const auto common = std::make_shared<Encounter>("common", Encounter::EnemyCounts{{enemy, 3}}, 10, 6, true, false);
    workshop->registerEncounter(common);
    workshop->validateSpawnCapacity();
    const auto waves = common->planWaves(*workshop, 1.0);
    CHECK(waves.size() == 3 && waves[0].startSecond == 0 && waves[1].startSecond == 4 && waves[2].lastDefeatSecond == 10);
    CHECK(common->planWaves(*workshop, 1.0).back().lastDefeatSecond == 10);
    CHECK(common->estimateDuration(*workshop, 1.0, 20.0) == 7.0);
    expectError<SpawnCapacityError>([&] { common->estimateDuration(*workshop, 1.0, 5.0); });
    CHECK(common->verifyThreatBudget(1.0) == 6);
    expectError<SpawnCapacityError>([&] { common->verifyThreatBudget(2.0); });
    expectError<SpawnCapacityError>([&] { common->planWaves(*tower, 1.0); });

    LevelZone oneWaveZone("arena", "Arena", 3.0, 3.0);
    oneWaveZone.placeSpawnPoint(SpawnPoint("left", 1, 1, EnemyKind::Melee, 1, 0));
    auto oneWave = std::make_shared<Encounter>("one", Encounter::EnemyCounts{{enemy, 2}}, 5, 10, false, true);
    oneWaveZone.registerEncounter(oneWave);
    expectError<SpawnCapacityError>([&] { oneWaveZone.validateSpawnCapacity(); });
    expectError<SpawnCapacityError>([&] { oneWave->planWaves(oneWaveZone, 1.0); });
    oneWaveZone.placeSpawnPoint(SpawnPoint("right", 2, 1, EnemyKind::Melee, 1, 0));
    oneWaveZone.validateSpawnCapacity();
    const auto simultaneous = oneWave->planWaves(oneWaveZone, 1.0);
    CHECK(simultaneous.size() == 2 && simultaneous[1].startSecond == 0 && simultaneous[1].lastDefeatSecond == 4);
    auto spaced = std::make_shared<Encounter>("spaced", Encounter::EnemyCounts{{enemy, 3}}, 7, 10, false, false);
    LevelZone staggered("staggered", "Staggered", 3.0, 3.0);
    staggered.placeSpawnPoint(SpawnPoint("both", 1, 1, EnemyKind::Melee, 2, 1));
    const auto staggeredWaves = spaced->planWaves(staggered, 1.0);
    CHECK(staggeredWaves.size() == 2 && staggeredWaves[1].startSecond == 3 && staggeredWaves[1].lastDefeatSecond == 6);

    RewardTable reward("loot", {{"coin", 1}, {"gem", 3}, {"disabled", 0}},
                       {{"coin", 4}, {"gem", 2}, {"disabled", 1}}, {"coin"});
    CHECK(reward.expectedQuantity("coin") == 4.0 && reward.expectedQuantity("gem") == 1.5);
    CHECK(reward.expectedQuantity("disabled") == 0.0 && reward.expectedQuantity("absent") == 0.0);
    CHECK(reward.rollRewards(5) == reward.rollRewards(5));
    for (std::uint64_t seed = 0; seed < 50; ++seed) {
        const auto rewards = reward.rollRewards(seed);
        CHECK(rewards.at("coin") == 4 && !rewards.contains("disabled"));
    }
    expectError<QuestRewardError>([] { RewardTable("invalid", {{"coin", 1}}, {}); });

    Quest routeQuest("route", "Quest", reward, true);
    routeQuest.registerObjective(QuestObjective("b", EventType::Interact, beach, 1, {"a"}));
    routeQuest.registerObjective(QuestObjective("a", EventType::Interact, beach, 2));
    CHECK((routeQuest.orderObjectives() == std::vector<std::string>{"a", "b"}));
    expectError<QuestRewardError>([&] { routeQuest.claimRewards(42); });
    CHECK(!routeQuest.applyProgress(EventType::Interact, *workshop, 100));
    CHECK(!routeQuest.applyProgress(EventType::Interact, *beach, 100));
    CHECK(routeQuest.objectives().at("a").progressCount() == 2 && routeQuest.objectives().at("b").progressCount() == 0);
    CHECK(routeQuest.applyProgress(EventType::Interact, *beach, 1));
    CHECK(!routeQuest.applyProgress(EventType::Interact, *beach, 1));
    CHECK(routeQuest.claimRewards(42) == reward.rollRewards(42));
    expectError<QuestRewardError>([&] { routeQuest.claimRewards(42); });

    Quest invalid("invalid", "Invalid", reward, false);
    invalid.registerObjective(QuestObjective("a", EventType::Interact, beach, 1, {"b"}));
    expectError<QuestRewardError>([&] { invalid.orderObjectives(); });
    invalid.registerObjective(QuestObjective("b", EventType::Interact, beach, 1, {"a"}));
    expectError<DependencyCycleError>([&] { invalid.applyProgress(EventType::Interact, *beach, 1); });

    Quest definition("definition", "Definition", reward, true);
    definition.registerObjective(QuestObjective("enter", EventType::EnterZone, tower, 1));
    const auto& savedQuest = design.registerQuest(definition);
    auto simulation = savedQuest;
    CHECK(simulation.applyProgress(EventType::EnterZone, *tower, 1));
    CHECK(savedQuest.objectives().at("enter").progressCount() == 0);
    GameLevel next("next", "Second level", scene, "beach", "end", true);
    const auto otherBeach = next.registerZone(LevelZone("beach", "Other beach", 5, 5));
    const auto end = next.registerZone(LevelZone("end", "End", 5, 5));
    otherBeach->placeSpawnPoint(SpawnPoint("other", 1, 1, EnemyKind::Melee, 1, 2));
    otherBeach->registerEncounter(common);
    next.connectZones(*otherBeach, *end, 4.0);
    expectError<ProjectConflictError>([&] { next.connectZones(*beach, *end, 5.0); });
    CHECK(!definition.applyProgress(EventType::EnterZone, *otherBeach, 1));

    CHECK(&design.registerLevel(std::move(first)).scene() == scene.get());
    design.registerLevel(std::move(next));
    design.setStartingLevel("first");
    design.setLevelOrder({"first"});
    expectError<UnreachableZoneError>([&] { design.validatePlayableDesign(); });
    expectError<ProjectConflictError>([&] { design.setLevelOrder({"first", "first"}); });
    design.setLevelOrder({"first", "next"});
    design.validatePlayableDesign();
    CHECK(std::abs(design.estimateCampaignMinutes(1.0, 10.0) - (10.0 + 10.0 / 60.0)) < 1e-9);
    design.setDesignFlags({"bridge_open"});
    CHECK(std::abs(design.estimateCampaignMinutes(1.0, 10.0) - (7.0 + 10.0 / 60.0)) < 1e-9);
    GameLevel optional("optional", "Optional", scene, "spawn", "end", false);
    const auto optionalSpawn = optional.registerZone(LevelZone("spawn", "Spawn", 3, 3));
    const auto optionalEnd = optional.registerZone(LevelZone("end", "End", 3, 3));
    optional.connectZones(*optionalSpawn, *optionalEnd, 30.0);
    optionalSpawn->placeSpawnPoint(SpawnPoint("optional_spawn", 1, 1, EnemyKind::Melee, 1, 0));
    const auto mandatoryFight = std::make_shared<Encounter>("one_required", Encounter::EnemyCounts{{enemy, 1}}, 10, 6, true, true);
    optionalSpawn->registerEncounter(mandatoryFight);
    design.registerLevel(std::move(optional));
    design.setLevelOrder({"first", "next", "optional"});
    design.validatePlayableDesign();
    CHECK(std::abs(design.estimateCampaignMinutes(1.0, 10.0) - (7.0 + 12.0 / 60.0)) < 1e-9);
    design.advanceVersion();
    CHECK(design.version() == 2);

    GameDesign foreign("foreign");
    GameLevel isolated("solo", "Solo", scene, "beach", "exit", true);
    const auto clone = isolated.registerZone(LevelZone("beach", "Beach clone", 3, 3));
    const auto isolatedExit = isolated.registerZone(LevelZone("exit", "Exit", 3, 3));
    isolated.connectZones(*clone, *isolatedExit, 2, "key");
    foreign.registerLevel(std::move(isolated));
    foreign.setStartingLevel("solo");
    foreign.setLevelOrder({"solo"});
    expectError<UnreachableZoneError>([&] { foreign.validatePlayableDesign(); });
    foreign.setDesignFlags({"key"});
    foreign.validatePlayableDesign();
    Quest foreignQuest("foreignQuest", "Foreign quest", reward, true);
    foreignQuest.registerObjective(QuestObjective("enter", EventType::EnterZone, beach, 1));
    foreign.registerQuest(foreignQuest);
    expectError<UnreachableZoneError>([&] { foreign.validatePlayableDesign(); });
    std::cout << "Game design and GameProject integration passed\n";
}
