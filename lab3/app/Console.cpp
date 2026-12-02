#include "Console.h"

#include "AssetCatalog.h"
#include "AudioAsset.h"
#include "Backlog.h"
#include "BugTracker.h"
#include "BuildPipeline.h"
#include "GameDesign.h"
#include "LevelZone.h"
#include "Prefab.h"
#include "ReleaseCandidate.h"
#include "Scene.h"
#include "TextureAsset.h"
#include "exceptions.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>

namespace {

using namespace gamedev;
using namespace std::chrono;

constexpr std::uint64_t kib = 1024;
constexpr std::string_view levelId = "lighthouse";
constexpr std::string_view textureId = "lamp";
constexpr std::string_view soundId = "waves";
const std::set<std::string> releaseCases{"fps", "load", "memory", "draw"};

sys_seconds now()
{
    return floor<seconds>(system_clock::now());
}

std::string readLine(std::string_view prompt, bool allowEmpty = false)
{
    for (;;) {
        std::cout << prompt << std::flush;
        std::string line;
        std::getline(std::cin, line);
        const auto first = line.find_first_not_of(" \t\r");
        if (first != std::string::npos) {
            return line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
        }
        if (allowEmpty) {
            return {};
        }
        std::cout << "Введи значение.\n";
    }
}

template <typename Number>
Number readNumber(std::string_view prompt, Number min, Number max)
{
    for (;;) {
        const auto line = readLine(prompt);
        Number value{};
        const auto end = line.data() + line.size();
        const auto [parsed, error] = std::from_chars(line.data(), end, value);
        if (error == std::errc{} && parsed == end && value >= min && value <= max) {
            return value;
        }
        std::cout << "Введи число от " << min << " до " << max << ".\n";
    }
}

std::string_view taskStatus(TaskStatus status)
{
    switch (status) {
    case TaskStatus::Ready: return "в списке задач";
    case TaskStatus::Assigned: return "назначена";
    case TaskStatus::InProgress: return "в работе";
    case TaskStatus::Done: return "завершена";
    }
    return {};
}

std::string_view rolloutStatus(RolloutStatus status)
{
    switch (status) {
    case RolloutStatus::Active: return "идёт";
    case RolloutStatus::Paused: return "на паузе";
    case RolloutStatus::Completed: return "завершён";
    case RolloutStatus::Cancelled: return "отменён";
    }
    return {};
}

AssetRevision::Bytes readFile(const std::string& path, std::uint64_t maxBytes)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл «" + path + "».");
    }
    const auto size = file.tellg();
    if (size <= 0 || static_cast<std::uint64_t>(size) > maxBytes) {
        throw std::runtime_error("Размер файла должен быть от 1 до " + std::to_string(maxBytes) + " байт.");
    }
    AssetRevision::Bytes bytes(static_cast<std::size_t>(size));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
        throw std::runtime_error("Не удалось прочитать файл «" + path + "».");
    }
    return bytes;
}

GameProject::Limits projectLimits()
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

GameLevel& addLevel(GameDesign& design, const std::shared_ptr<const GameAsset>& texture)
{
    auto scene = std::make_shared<Scene>("coast", "Побережье", 30, 30, 30);
    auto lamp = std::make_shared<Prefab>("lamp", "Фонарь", 1, 1, GameAsset::References{texture});
    scene->placeObject(lamp->instantiate("beach_lamp", 2, 2, 1));

    GameLevel level(std::string{levelId}, "Маяк", scene, "beach", "tower", true);
    const auto beach = level.registerZone(LevelZone("beach", "Берег", 10, 10));
    const auto workshop = level.registerZone(LevelZone("workshop", "Мастерская", 10, 10));
    const auto tower = level.registerZone(LevelZone("tower", "Башня", 10, 10));
    level.connectZones(*beach, *workshop, 2);
    level.connectZones(*workshop, *tower, 4);
    level.connectZones(*beach, *tower, 3, "bridge_open");
    auto& registered = design.registerLevel(std::move(level));
    design.setStartingLevel(std::string{levelId});
    design.setLevelOrder({std::string{levelId}});
    return registered;
}

GameProject& openProject(GameStudio& studio)
{
    auto& project = studio.openProject("lighthouse", "Маяк", projectLimits());
    auto& developer = studio.registerMember("developer", "Разработчик", {Skill::Programming}, 24);
    auto& reviewer = studio.registerMember("reviewer", "Ревьюер", {Skill::Programming}, 16);
    studio.allocateMember(project, developer, 16);
    studio.allocateMember(project, reviewer, 12);

    const auto texture = std::make_shared<TextureAsset>(std::string{textureId}, "Фонарь", "png", 64, 64, 4, 3);
    const auto sound = std::make_shared<AudioAsset>(std::string{soundId}, "Волны", "ogg", 2, 48000, 1, 16);
    auto& catalog = project.assetCatalog();
    catalog.registerAsset(texture, AssetRevision(texture->id(), 1, now(), AssetRevision::Bytes(120 * kib, 1)));
    catalog.registerAsset(sound, AssetRevision(sound->id(), 1, now(), AssetRevision::Bytes(80 * kib, 2)));
    catalog.linkAssets(*texture, *sound, 1);
    return project;
}

BuildProfile desktopProfile()
{
    const PlatformTarget target("desktop", "x86_64", {"sound"}, {CompressionMode::None},
                                {OptimizationMode::Release}, 1024 * kib);
    return BuildProfile("release", target, OptimizationMode::Release, {"sound"}, CompressionMode::None);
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

} // namespace

using namespace gamedev;
using namespace std::chrono;

Console::Console()
    : studio_("studio", "Студия Маяк"),
      project_(openProject(studio_)),
      level_(addLevel(project_.design(), project_.assetCatalog().findAsset(std::string{textureId}))),
      profile_(desktopProfile()),
      suite_(releaseSuite(profile_)),
      channel_("production", project_.id(), "Основной", 100, 15, 0.02, 100)
{
}

void Console::runMenu(std::string_view title, std::initializer_list<MenuItem> menu, std::string_view back)
{
    for (;;) {
        std::cout << '\n' << title << '\n';
        int index = 1;
        for (const auto& item : menu) {
            std::cout << index++ << ". " << item.label << '\n';
        }
        std::cout << "0. " << back << '\n';
        const auto choice = readNumber("> ", 0, static_cast<int>(menu.size()));
        if (choice == 0) {
            return;
        }
        try {
            (this->*(menu.begin()[choice - 1].action))();
        } catch (const std::ios_base::failure&) {
            throw;
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

void Console::run()
{
    std::cout << "Проект «Маяк». В нём уже есть уровень, три зоны, команда и два ресурса.\n"
              << "Изменения сохраняются до выхода из приложения.\n";
    runMenu("ЛР3 · Разработка игр", {
        {"Задачи команды", &Console::planning},
        {"Уровень и маршруты", &Console::design},
        {"Ресурсы и сцена", &Console::resources},
        {"Сборки", &Console::builds},
        {"Тестирование и выпуск", &Console::releases},
    }, "Выход");
}

void Console::planning()
{
    runMenu("Задачи команды", {
        {"Добавить задачу", &Console::addTask},
        {"Показать задачи", &Console::listTasks},
        {"Добавить зависимость между задачами", &Console::linkTasks},
        {"Назначить и начать задачу", &Console::startTask},
        {"Подтвердить ревью и завершить задачу", &Console::finishTask},
    });
}

void Console::addTask()
{
    const auto id = readLine("ID задачи: ");
    const auto title = readLine("Название задачи: ");
    const auto hours = readNumber("Оценка в часах (1–16): ", 1, 16);
    const auto priority = readNumber("Приоритет (1 — обычный, 2 — высокий): ", 1, 2);
    const auto deadline = readNumber("Срок через сколько дней (0–90): ", 0, 90);
    auto task = std::make_shared<DevTask>(
        id, project_.id(), title, priority == 1 ? TaskPriority::Normal : TaskPriority::High,
        Skill::Programming, hours, floor<days>(now()) + days{deadline});
    project_.backlog().registerTask(task);
    taskTitles_.emplace(id, title);
    std::cout << "Добавлена задача " << id << ".\n";
}

void Console::listTasks()
{
    if (taskTitles_.empty()) {
        std::cout << "Задач пока нет.\n";
    }
    for (const auto& [id, title] : taskTitles_) {
        const auto task = project_.backlog().findTask(id);
        std::cout << id << " — " << title << ", " << task->estimatedHours() << " ч., "
                  << taskStatus(task->status());
        if (const auto member = task->assignee()) {
            std::cout << ", исполнитель " << member->id();
        }
        for (const auto& dependency : task->dependencies()) {
            std::cout << ", после " << dependency.predecessor()->id();
        }
        std::cout << '\n';
    }
}

std::shared_ptr<DevTask> Console::askTask(std::string_view prompt)
{
    const auto id = readLine(prompt);
    auto task = project_.backlog().findTask(id);
    if (!task) {
        throw std::runtime_error("Задача «" + id + "» не найдена.");
    }
    return task;
}

void Console::linkTasks()
{
    const auto task = askTask("ID зависимой задачи: ");
    const auto prerequisite = askTask("ID задачи, которую нужно завершить первой: ");
    task->addPrerequisite(prerequisite, 0);
    std::cout << task->id() << " зависит от " << prerequisite->id() << ".\n";
}

void Console::startTask()
{
    const auto task = askTask("ID задачи: ");
    const auto day = floor<days>(now());
    if (task->status() == TaskStatus::Ready) {
        const auto ready = project_.backlog().rankReadyTasks(day);
        if (std::find(ready.begin(), ready.end(), task) == ready.end()) {
            throw std::runtime_error("Сначала заверши задачи, от которых зависит эта задача.");
        }
        project_.team().assignTask(task, day);
    }
    task->startWork(day);
    std::cout << task->id() << " в работе. Исполнитель " << task->assignee()->id() << ".\n";
}

void Console::finishTask()
{
    const auto task = askTask("ID задачи в работе: ");
    const auto day = floor<days>(now());
    if (task->status() != TaskStatus::InProgress) {
        throw std::runtime_error("Сначала начни задачу.");
    }
    const auto reviewers = project_.team().chooseReviewers(*task, day);
    std::set<std::string> approvals;
    for (const auto& reviewer : reviewers) {
        const auto id = readLine("Подтверди ревью, введя ID " + reviewer->id() + ": ");
        if (id != reviewer->id()) {
            throw std::runtime_error("Ревью не подтверждено. Проверь ID ревьюера.");
        }
        approvals.insert(id);
    }
    task->completeTask(approvals, day);
    std::cout << task->id() << " завершена.\n";
}

void Console::design()
{
    runMenu("Уровень «Маяк»", {
        {"Показать зоны и переходы", &Console::listZones},
        {"Добавить зону", &Console::addZone},
        {"Соединить зоны", &Console::connectZones},
        {"Включить или выключить условие перехода", &Console::toggleFlag},
        {"Найти кратчайший маршрут", &Console::findRoute},
    });
}

void Console::listZones()
{
    for (const auto& [id, zone] : level_.zones()) {
        std::cout << id << " — " << zone->name() << '\n';
    }
    for (const auto& connection : level_.connections()) {
        std::cout << connection.source().id() << " → " << connection.destination().id()
                  << ", " << connection.travelMinutes() << " мин.";
        if (connection.requiredFlag()) {
            std::cout << ", условие " << *connection.requiredFlag()
                      << (project_.design().designFlags().contains(*connection.requiredFlag()) ? " включено" : " выключено");
        }
        std::cout << '\n';
    }
}

void Console::addZone()
{
    const auto id = readLine("ID новой зоны: ");
    const auto name = readLine("Название зоны: ");
    const auto width = readNumber("Ширина в метрах: ", 0.1, 1000.0);
    const auto height = readNumber("Длина в метрах: ", 0.1, 1000.0);
    level_.registerZone(LevelZone(id, name, width, height));
    std::cout << "Добавлена зона " << id << ".\n";
}

void Console::connectZones()
{
    const auto start = readLine("ID зоны отправления: ");
    const auto end = readLine("ID зоны назначения: ");
    const auto from = level_.zones().find(start);
    const auto to = level_.zones().find(end);
    if (from == level_.zones().end() || to == level_.zones().end()) {
        throw std::runtime_error("Одна из зон не найдена. Посмотри список зон.");
    }
    const auto minutes = readNumber("Время перехода в минутах: ", 0.01, 1000.0);
    const auto flag = readLine("Условие перехода (Enter для свободного перехода): ", true);
    level_.connectZones(*from->second, *to->second, minutes,
                        flag.empty() ? std::nullopt : std::optional<std::string>{flag});
    std::cout << "Добавлен переход " << start << " → " << end << ".\n";
}

void Console::toggleFlag()
{
    const auto flag = readLine("Условие (например, bridge_open): ");
    auto flags = project_.design().designFlags();
    const auto enabled = !flags.contains(flag);
    if (enabled) {
        flags.insert(flag);
    } else {
        flags.erase(flag);
    }
    project_.design().setDesignFlags(std::move(flags));
    std::cout << flag << (enabled ? " включено.\n" : " выключено.\n");
}

void Console::findRoute()
{
    const auto start = readLine("ID начальной зоны: ");
    const auto end = readLine("ID конечной зоны: ");
    const auto route = level_.shortestRoute(start, end, project_.design().designFlags());
    std::string_view separator;
    for (const auto& id : route.zoneIds) {
        std::cout << separator << level_.zones().at(id)->name();
        separator = " → ";
    }
    std::cout << " (" << route.travelMinutes << " мин.)\n";
}

void Console::resources()
{
    runMenu("Ресурсы и сцена", {
        {"Показать каталог ресурсов и объекты сцены", &Console::listResources},
        {"Добавить файл в каталог", &Console::addResource},
        {"Разместить объект с ресурсом", &Console::placeObject},
        {"Проверить бюджет ресурсов текущей сцены", &Console::checkBudget},
    });
}

void Console::listResources()
{
    for (const auto& [id, asset] : project_.assetCatalog().assets()) {
        std::cout << id << " — " << asset->name() << " (" << asset->format() << ")\n";
    }
    for (const auto& [id, object] : level_.scene().objects()) {
        std::cout << "Объект " << id << " в точке (" << object.xMeters() << ", " << object.yMeters() << ")\n";
    }
}

void Console::addResource()
{
    auto& catalog = project_.assetCatalog();
    const auto id = readLine("ID ресурса: ");
    const auto name = readLine("Название ресурса: ");
    const auto path = readLine("Путь к файлу PNG или OGG: ");
    const auto dot = path.find_last_of('.');
    const auto format = dot == std::string::npos ? "" : path.substr(dot + 1);
    auto bytes = readFile(path, catalog.budget().maxTotalBytes());
    const auto asset = std::make_shared<GameAsset>(id, name, format);
    catalog.registerAsset(asset, AssetRevision(id, 1, now(), std::move(bytes)));
    std::cout << "Ресурс " << id << " добавлен.\n";
}

void Console::placeObject()
{
    auto& scene = level_.scene();
    const auto id = readLine("ID объекта: ");
    const auto asset = project_.assetCatalog().findAsset(readLine("ID ресурса: "));
    if (!asset) {
        throw std::runtime_error("Ресурс не найден. Посмотри каталог ресурсов.");
    }
    const auto x = readNumber("Координата X (м): ", 0.0, scene.widthMeters());
    const auto y = readNumber("Координата Y (м): ", 0.0, scene.heightMeters());
    const auto width = readNumber("Ширина объекта (м): ", 0.01, scene.widthMeters());
    const auto height = readNumber("Длина объекта (м): ", 0.01, scene.heightMeters());
    scene.placeObject(SceneObject(id, x, y, width, height, nullptr, {asset}));
    std::cout << "Объект " << id << " размещён.\n";
}

void Console::checkBudget()
{
    const auto& catalog = project_.assetCatalog();
    const auto revisions = catalog.resolveAssetVersions(level_.scene().collectSceneAssetIds());
    const auto usage = catalog.budget().checkCatalogBudget(catalog.assets(), revisions);
    for (const auto& [id, revision] : revisions) {
        std::cout << id << " — ревизия " << revision->version() << ", " << revision->byteSize() << " байт.\n";
    }
    std::cout << "Ресурсы сцены: " << usage.totalBytes << " из "
              << catalog.budget().maxTotalBytes() << " байт.\n";
}

void Console::builds()
{
    runMenu("Сборки игрового проекта", {
        {"Поставить сборку в очередь", &Console::queueBuild},
        {"Выполнить следующую сборку", &Console::runBuild},
        {"Показать очередь и готовые сборки", &Console::listBuilds},
    });
}

void Console::queueBuild()
{
    const auto label = readLine("Метка ревизии: ");
    const auto path = readLine("Путь к исходному файлу (Enter для учебной ревизии): ", true);
    const auto priority = readNumber("Приоритет сборки (1–10): ", 1, 10);
    const auto bytes = path.empty() ? AssetRevision::Bytes(label.begin(), label.end()) : readFile(path, 1024 * kib);
    const auto time = now();
    const auto sourcePath = path.empty() ? "game/project.txt" : "game/" + std::filesystem::path(path).filename().string();
    const SourceRevision source(label, {{sourcePath, AssetRevision::hashContent(bytes)}}, time);
    const auto job = project_.pipeline().queueBuild(source, profile_, project_.design(), project_.assetCatalog(), priority, time);
    std::cout << "Сборка поставлена в очередь. ID задания " << job->id() << ".\n";
}

void Console::runBuild()
{
    auto& pipeline = project_.pipeline();
    if (pipeline.pendingJobCount() == 0) {
        std::cout << "Очередь пуста. Сначала добавь сборку.\n";
        return;
    }
    const auto build = pipeline.runNextBuild(now());
    if (!build || !build->verifyBuildIntegrity()) {
        throw std::runtime_error("Сборка не завершилась успешно.");
    }
    std::cout << "Готова сборка " << build->id() << ".\n";
    for (const auto& artifact : build->artifacts()) {
        std::cout << artifact.name() << " — " << artifact.byteSize() << " байт.\n";
    }
}

void Console::listBuilds()
{
    const auto& pipeline = project_.pipeline();
    std::cout << "В очереди: " << pipeline.pendingJobCount() << ", с ошибками: " << pipeline.failedJobCount() << ".\n";
    for (const auto& [id, build] : pipeline.builds()) {
        std::cout << id << " — артефактов: " << build->artifacts().size() << '\n';
    }
}

void Console::releases()
{
    runMenu("Тестирование и выпуск игрового проекта", {
        {"Ввести результаты проверок сборки", &Console::measureBuild},
        {"Начать выпуск проверенной сборки", &Console::publishBuild},
        {"Добавить статистику выпуска", &Console::observeRelease},
        {"Показать состояние выпуска", &Console::showRelease},
        {"Откатить выпуск", &Console::rollbackRelease},
    });
}

void Console::measureBuild()
{
    if (project_.pipeline().builds().empty()) {
        std::cout << "Сначала создай сборку в разделе «Сборки».\n";
        return;
    }
    listBuilds();
    const auto id = readLine("ID готовой сборки: ");
    const auto& builds = project_.pipeline().builds();
    const auto build = builds.find(id);
    if (build == builds.end()) {
        throw std::runtime_error("Сборка «" + id + "» не найдена.");
    }
    const auto fps = readNumber("FPS (норма от 60): ", 0.0, 10000.0);
    const auto load = readNumber("Время загрузки в мс (норма до 100): ", 0.0, 1000000.0);
    const auto memory = readNumber("Память в байтах (норма до 2000): ", 0.0, 1000000000000.0);
    const auto draw = readNumber("Вызовы отрисовки (норма до 20): ", 0, 10000000);
    const auto time = now();
    auto run = suite_.planTestRun(build->second, releaseCases, id, time);
    run.recordMeasurement("fps", fps, time);
    run.recordMeasurement("load", load, time);
    run.recordMeasurement("memory", memory, time);
    run.recordMeasurement("draw", draw, time);
    run.finalizeTestRun(time);
    for (const auto& [caseId, result] : run.results()) {
        std::cout << caseId << " — " << (result.passed() ? "пройдено" : "не пройдено") << '\n';
    }
    std::cout << "Пройдено " << run.calculatePassRatio() * 100 << "% проверок.\n";
    runs_.insert_or_assign(id, std::move(run));
}

void Console::publishBuild()
{
    if (runs_.empty()) {
        std::cout << "Сначала введи результаты проверок сборки.\n";
        return;
    }
    std::cout << "Проверенные сборки:\n";
    for (const auto& [id, run] : runs_) {
        std::cout << id << " — пройдено " << run.calculatePassRatio() * 100 << "% проверок.\n";
    }
    const auto id = readLine("ID проверенной сборки: ");
    const auto run = runs_.find(id);
    if (run == runs_.end()) {
        throw std::runtime_error("Для этой сборки нет результатов проверок.");
    }
    const auto version = readLine("Версия выпуска (например, 1.0.0): ");
    if (!channel_.stableCandidate()) {
        std::cout << "При 100% версия сразу станет стабильной и будет доступна для отката следующих версий.\n";
    }
    const auto share = readNumber("Начальная доля выпуска в процентах (1–100): ", 1, 100);
    ReleaseCandidate candidate(id, version, run->second.buildReference(),
                               {ReleaseGate("production", releaseCases, 1, true, true)});
    candidate.attachEvidence(run->second);
    try {
        channel_.publishCandidate(candidate, project_.bugTracker(), suite_.budget(), share);
    } catch (const ReleaseBlockedError& error) {
        throw std::runtime_error(std::string("Выпуск заблокирован. ") + error.what());
    }
    showRelease();
}

void Console::observeRelease()
{
    if (!channel_.rollout() || channel_.rollout()->status() != RolloutStatus::Active) {
        throw std::runtime_error("Сейчас нет активного выпуска.");
    }
    const auto observations = readNumber("Количество наблюдений: ", 1, 1000000000);
    const auto errors = readNumber("Из них с ошибками: ", 0, observations);
    channel_.applyRolloutObservations(errors, observations);
    showRelease();
}

void Console::showRelease()
{
    if (const auto& stable = channel_.stableCandidate()) {
        std::cout << "Стабильная версия " << stable->version() << ".\n";
    }
    const auto& rollout = channel_.rollout();
    if (!rollout) {
        std::cout << "Текущего выпуска нет.\n";
        return;
    }
    std::cout << "Версия " << rollout->candidate()->version() << ", доля " << rollout->exposurePercent()
              << "%, выпуск " << rolloutStatus(rollout->status()) << ".\n";
}

void Console::rollbackRelease()
{
    channel_.rollbackChannel();
    std::cout << "Откат выполнен.\n";
    showRelease();
}
