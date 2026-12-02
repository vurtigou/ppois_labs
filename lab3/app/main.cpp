#include "AssetCatalog.h"
#include "AudioAsset.h"
#include "Backlog.h"
#include "BugTracker.h"
#include "BuildPipeline.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "Prefab.h"
#include "ReleaseCandidate.h"
#include "ReleaseChannel.h"
#include "Scene.h"
#include "Sprint.h"
#include "TestSuite.h"
#include "TextureAsset.h"
#include "exceptions.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace {

using namespace gamedev;
using namespace std::chrono;

constexpr std::uint64_t kib = 1024;
constexpr sys_days demoDay = year{2026} / November / 30;
constexpr sys_seconds demoTime{demoDay};
constexpr std::string_view levelId = "lighthouse";
constexpr std::string_view textureId = "lamp";
constexpr std::string_view soundId = "waves";
const std::set<std::string> releaseCases{"fps", "load", "memory", "draw"};

GameProject::Limits demoLimits()
{
    GameProject::Limits limits;
    limits.minimumReviewers = 1;
    limits.priorityWeights = {{TaskPriority::Normal, 1}, {TaskPriority::High, 2}};
    limits.allowedAssetFormats = {"png", "ogg"};
    limits.maxTotalAssetBytes = 250 * kib;
    limits.maxTextureMemoryBytes = 32 * kib;
    limits.maxAudioBytes = 100 * kib;
    limits.buildCacheBytes = 2 * kib * kib;
    limits.blockingSeverities = {BugSeverity::Critical, BugSeverity::Blocker};
    return limits;
}

void addLevel(GameDesign& design, const std::shared_ptr<const GameAsset>& texture)
{
    auto scene = std::make_shared<Scene>("coast", "Побережье", 4, 10, 10);
    auto lamp = std::make_shared<Prefab>("lamp", "Фонарь", 1, 1, GameAsset::References{texture});
    scene->placeObject(lamp->instantiate("beach_lamp", 2, 2, 1));

    GameLevel level(std::string{levelId}, "Маяк", scene, "beach", "tower", true);
    const auto beach = level.registerZone(LevelZone("beach", "Берег", 10, 10));
    const auto workshop = level.registerZone(LevelZone("workshop", "Мастерская", 10, 10));
    const auto tower = level.registerZone(LevelZone("tower", "Башня", 10, 10));
    level.connectZones(*beach, *workshop, 2);
    level.connectZones(*workshop, *tower, 4);
    level.connectZones(*beach, *tower, 3, "bridge_open");
    design.registerLevel(std::move(level));
    design.setStartingLevel(std::string{levelId});
    design.setLevelOrder({std::string{levelId}});
}

GameProject& openDemo(GameStudio& studio)
{
    auto& project = studio.openProject("lighthouse", "Маяк", demoLimits());
    auto& developer = studio.registerMember("developer", "Разработчик", {Skill::Programming}, 24);
    auto& reviewer = studio.registerMember("reviewer", "Ревьюер", {Skill::Programming}, 16);
    studio.allocateMember(project, developer, 16);
    studio.allocateMember(project, reviewer, 12);

    const auto texture = std::make_shared<TextureAsset>(std::string{textureId}, "Фонарь", "png", 64, 64, 4, 3);
    const auto sound = std::make_shared<AudioAsset>(std::string{soundId}, "Волны", "ogg", 2, 48000, 1, 16);
    auto& catalog = project.assetCatalog();
    catalog.registerAsset(texture, AssetRevision(texture->id(), 1, demoTime, AssetRevision::Bytes(120 * kib, 1)));
    catalog.registerAsset(sound, AssetRevision(sound->id(), 1, demoTime, AssetRevision::Bytes(80 * kib, 2)));
    catalog.linkAssets(*texture, *sound, 1);
    addLevel(project.design(), texture);
    return project;
}

std::shared_ptr<DevTask> registerTask(GameProject& project, std::string id, std::string title, int hours)
{
    auto task = std::make_shared<DevTask>(std::move(id), project.id(), std::move(title), TaskPriority::Normal,
                                         Skill::Programming, hours, demoDay + days{4});
    project.backlog().registerTask(task);
    return task;
}

void completeTask(GameProject& project, const std::shared_ptr<DevTask>& task, sys_days day)
{
    project.team().assignTask(task, day);
    const auto reviewers = project.team().chooseReviewers(*task, day);
    std::set<std::string> approvals;
    for (const auto& reviewer : reviewers) {
        approvals.insert(reviewer->id());
    }
    task->startWork(day);
    task->completeTask(approvals, day);
}

void showPlanning(GameProject& project)
{
    const auto route = registerTask(project, "route", "Спроектировать маршрут", 8);
    const auto lighting = registerTask(project, "lighting", "Настроить освещение", 6);
    lighting->addPrerequisite(route, 1);
    const auto friday = demoDay + days{4};
    auto& sprint = project.startSprint(Sprint("coast-sprint", demoDay, friday, 20), {route->id(), lighting->id()});
    std::cout << "Свободно в спринте: " << sprint.forecastHours().unallocatedHours << " ч.\n";

    completeTask(project, route, demoDay);
    completeTask(project, lighting, demoDay + days{1});
    sprint.closeSprint(friday, project.backlog());
    std::cout << "Маршрут и освещение проверены. Спринт закрыт.\n";
}

const GameLevel& demoLevel(GameProject& project)
{
    return project.design().levels().at(std::string{levelId});
}

void showRoute(const GameLevel& level, const std::set<std::string>& flags)
{
    const auto route = level.shortestRoute(level.entryZoneId(), level.exitZoneId(), flags);
    std::string_view separator;
    for (const auto& id : route.zoneIds) {
        std::cout << separator << level.zones().at(id)->name();
        separator = " → ";
    }
    std::cout << " (" << route.travelMinutes << " мин.)\n";
}

void showDesign(GameProject& project)
{
    project.design().validatePlayableDesign();
    const auto& level = demoLevel(project);
    std::cout << "Мост закрыт: ";
    showRoute(level, {});
    std::cout << "Мост открыт: ";
    showRoute(level, {"bridge_open"});
}

void showResources(GameProject& project)
{
    auto& catalog = project.assetCatalog();
    const auto& scene = demoLevel(project).scene();
    const auto revisions = catalog.resolveAssetVersions(scene.collectSceneAssetIds());
    const auto usage = catalog.budget().checkCatalogBudget(catalog.assets(), revisions);
    for (const auto& [id, revision] : revisions) {
        std::cout << catalog.assets().at(id)->name() << ": ревизия " << revision->version()
                  << ", " << revision->byteSize() / kib << " КиБ\n";
    }
    std::cout << "Пакет ресурсов: " << usage.totalBytes / kib << " из "
              << catalog.budget().maxTotalBytes() / kib << " КиБ.\n";
}

BuildProfile demoProfile()
{
    const PlatformTarget target("desktop", "x86_64", {"sound"}, {CompressionMode::None},
                                {OptimizationMode::Release}, 1024 * kib);
    return BuildProfile("release", target, OptimizationMode::Release, {"sound"}, CompressionMode::None);
}

std::shared_ptr<const GameBuild> makeBuild(
    GameProject& project, const BuildProfile& profile, const std::string& label, sys_seconds time)
{
    const AssetRevision::Bytes sourceBytes(label.begin(), label.end());
    const SourceRevision source(label, {{"src/lighthouse.cpp", AssetRevision::hashContent(sourceBytes)}}, time);
    auto& pipeline = project.pipeline();
    pipeline.queueBuild(source, profile, project.design(), project.assetCatalog(), 1, time);
    auto build = pipeline.runNextBuild(time);
    if (!build || !build->verifyBuildIntegrity()) {
        throw BuildIntegrityError("Не удалось подготовить демонстрационную сборку.");
    }
    return build;
}

void showBuild(GameProject& project)
{
    const auto profile = demoProfile();
    const auto first = makeBuild(project, profile, "demo", demoTime);
    const auto repeated = makeBuild(project, profile, "demo", demoTime);
    for (const auto& artifact : first->artifacts()) {
        std::cout << "Артефакт " << artifact.name() << ": " << artifact.byteSize() << " байт.\n";
    }
    const auto cacheHit = &first->artifacts() == &repeated->artifacts();
    std::cout << "Повторная сборка: " << (cacheHit ? "артефакты взяты из кэша" : "артефакты созданы заново") << ".\n";
}

TestSuite releaseSuite(const BuildProfile& profile)
{
    TestSuite suite("release", "Проверки перед выпуском", {"mandatory"},
                    PerformanceBudget(profile.target(), 60, 100, 2000, 20));
    suite.registerCase(GameTestCase("fps", "FPS", {"mandatory"}, TestMetric::FramesPerSecond,
                                    MetricComparator::AtLeast, 60, {}));
    suite.registerCase(GameTestCase("load", "Загрузка", {}, TestMetric::LoadTimeMs, MetricComparator::AtMost, {}, 100));
    suite.registerCase(GameTestCase("memory", "Память", {}, TestMetric::MemoryBytes, MetricComparator::AtMost, {}, 2000));
    suite.registerCase(GameTestCase("draw", "Отрисовка", {}, TestMetric::DrawCalls, MetricComparator::AtMost, {}, 20));
    return suite;
}

TestRun measure(const TestSuite& suite, const std::shared_ptr<const GameBuild>& build, double fps)
{
    const auto time = build->builtAt();
    auto run = suite.planTestRun(build, releaseCases, build->id(), time);
    run.recordMeasurement("fps", fps, time);
    run.recordMeasurement("load", 90, time);
    run.recordMeasurement("memory", 1000, time);
    run.recordMeasurement("draw", 20, time);
    run.finalizeTestRun(time);
    return run;
}

void publishStable(ReleaseChannel& channel, GameProject& project, const BuildProfile& profile,
                   const TestSuite& suite, const ReleaseGate& gate)
{
    const auto build = makeBuild(project, profile, "stable", demoTime);
    ReleaseCandidate stable("stable", "1.0", build, {gate});
    stable.attachEvidence(measure(suite, build, 60));
    channel.publishCandidate(stable, project.bugTracker(), suite.budget(), 10);
    while (channel.rollout()->status() == RolloutStatus::Active) {
        channel.applyRolloutObservations(0, 400);
    }
}

ReleaseCandidate fixRegression(GameProject& project, const BuildProfile& profile,
                               const TestSuite& suite, const ReleaseGate& gate)
{
    auto& tracker = project.bugTracker();
    const auto badBuild = makeBuild(project, profile, "slow", demoTime + seconds{1});
    const auto failure = measure(suite, badBuild, 54);
    auto bug = tracker.fileFromFailure(failure, "fps", BugSeverity::Critical, "FPS-1");
    ReleaseCandidate failed("slow", "1.1", badBuild, {gate});
    failed.attachEvidence(failure);
    failed.evaluateCandidate(tracker, suite.budget());
    std::cout << "Демонстрационный замер 54 FPS: выпуск "
              << (failed.passedReleaseGates() ? "разрешён" : "заблокирован") << ".\n";

    const auto fix = registerTask(project, "fix-fps", "Исправить падение FPS", 4);
    bug->attachFixTask(fix);
    completeTask(project, fix, demoDay);
    const auto fixedBuild = makeBuild(project, profile, "fixed", demoTime + seconds{2});
    const auto success = measure(suite, fixedBuild, 67);
    bug->verifyFix(success);
    ReleaseCandidate fixed("fixed", "1.1", fixedBuild, {gate});
    fixed.attachEvidence(success);
    return fixed;
}

void showRelease(GameProject& project)
{
    const auto profile = demoProfile();
    const auto suite = releaseSuite(profile);
    const ReleaseGate gate("production", releaseCases, 1, true, true);
    ReleaseChannel channel("production", project.id(), "Основной", 10, 15, 0.02, 100);
    publishStable(channel, project, profile, suite, gate);

    auto fixed = fixRegression(project, profile, suite, gate);
    channel.publishCandidate(fixed, project.bugTracker(), suite.budget(), 10);
    std::cout << "Демонстрационный замер 67 FPS: исправление подтверждено, выпуск начат на 10%.\n";

    channel.applyRolloutObservations(4, 400);
    std::cout << "4 ошибки из 400: доля выпуска " << channel.rollout()->exposurePercent() << "%.\n";
    const auto status = channel.applyRolloutObservations(20, 400);
    std::cout << "20 ошибок из 400: "
              << (status == RolloutStatus::Paused ? "выпуск на паузе" : "выпуск продолжается") << ".\n";
    channel.rollbackChannel();
    std::cout << "Откат к стабильной версии " << channel.stableCandidate()->version() << ".\n";
}

struct MenuItem {
    std::string_view label;
    void (*run)(GameProject&);
};

const std::array<MenuItem, 5> menu{{
    {"Студия и спринт", showPlanning},
    {"Дизайн уровня и маршруты", showDesign},
    {"Ресурсы и бюджет сцены", showResources},
    {"Сборка и кэш", showBuild},
    {"Тестирование, выпуск и откат", showRelease},
}};

void printMenu()
{
    std::cout << "\nЛР3 · Разработка игр\n";
    for (std::size_t index = 0; index < menu.size(); ++index) {
        std::cout << index + 1 << ". " << menu[index].label << '\n';
    }
    std::cout << "0. Выход\n> " << std::flush;
}

} // namespace

int main()
{
    for (std::string choice;;) {
        printMenu();
        if (!std::getline(std::cin, choice) || choice == "0") {
            return 0;
        }
        if (choice.size() != 1 || choice.front() < '1' ||
            static_cast<std::size_t>(choice.front() - '1') >= menu.size()) {
            std::cout << "Выбери номер пункта меню.\n";
            continue;
        }
        try {
            GameStudio studio("demo", "Студия Маяк");
            auto& project = openDemo(studio);
            menu[static_cast<std::size_t>(choice.front() - '1')].run(project);
        } catch (const GameDevError& error) {
            std::cerr << "Ошибка: " << error.what() << '\n';
        }
    }
}
