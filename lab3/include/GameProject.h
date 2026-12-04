#pragma once

#include "DevelopmentTeam.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace gamedev {

class AssetCatalog;
class Backlog;
class BugTracker;
class BuildPipeline;
class GameDesign;
class Milestone;
class ReleaseCandidate;
class ReleaseChannel;
class Sprint;
enum class BugSeverity;
enum class TaskPriority;

// Объединяет команду, задачи, дизайн, ресурсы, сборки и дефекты одной игры.
class GameProject {
public:
    struct Limits {
        std::size_t minimumReviewers{};
        std::map<TaskPriority, int> priorityWeights;
        std::set<std::string> allowedAssetFormats;
        std::uint64_t maxTotalAssetBytes{};
        std::uint64_t maxTextureMemoryBytes{};
        std::uint64_t maxAudioBytes{};
        std::map<std::string, std::uint64_t> formatByteCaps;
        std::uint64_t buildCacheBytes{};
        std::set<BugSeverity> blockingSeverities;
        std::map<BugSeverity, int> severityWeights;
    };

    struct MilestonePlan {
        std::chrono::sys_days finishDate;
        std::vector<std::string> criticalTaskIds;
    };

    struct ReleaseReadiness {
        std::string buildId;
        std::vector<std::string> unfinishedTaskIds;
        bool gatesPassed;

        // Показывает, выполнены ли все задачи контрольной точки и пройдены ли проверки выпуска.
        bool ready() const noexcept;
    };

    // Создаёт проект и настраивает его команду, задачи, дизайн, ресурсы, сборки и учёт дефектов.
    GameProject(std::string id, std::string name, const Limits& projectLimits);
    // Освобождает принадлежащие проекту подсистемы и их данные.
    ~GameProject();
    // Запрещает создание копии проекта.
    GameProject(const GameProject&) = delete;
    // Запрещает копирующее присваивание для проекта.
    GameProject& operator=(const GameProject&) = delete;

    // Возвращает идентификатор проекта.
    const std::string& id() const noexcept;
    // Возвращает название проекта.
    const std::string& name() const noexcept;
    // Возвращает команду проекта для работы с назначениями.
    DevelopmentTeam& team() noexcept;
    // Возвращает список задач проекта для регистрации и планирования.
    Backlog& backlog() noexcept;
    // Возвращает описание игры для работы с уровнями и квестами.
    GameDesign& design() noexcept;
    // Возвращает каталог проекта для работы с игровыми ресурсами.
    AssetCatalog& assetCatalog() noexcept;
    // Возвращает конвейер проекта для постановки и выполнения сборок.
    BuildPipeline& pipeline() noexcept;
    // Возвращает реестр проекта для учёта дефектов.
    BugTracker& bugTracker() noexcept;

    // Проверяет сроки спринта, резервирует выбранные задачи в бэклоге и сохраняет спринт в проекте.
    Sprint& startSprint(const Sprint& sprint, const std::vector<std::string>& taskIds);
    // Сохраняет проверенную контрольную точку и возвращает прогноз завершения с критической цепочкой задач.
    MilestonePlan planMilestone(const Milestone& milestone);
    // Собирает список незавершённых обязательных задач и результат проверок кандидата на выпуск.
    ReleaseReadiness checkReleaseReadiness(const Milestone& milestone, const ReleaseCandidate& candidate) const;

private:
    // Ищет запланированную контрольную точку по идентификатору.
    const Milestone* findMilestone(std::string_view milestoneId) const;
    // Проверяет, что спринт ещё не начат, его идентификатор свободен и даты не пересекаются с активными спринтами.
    void validateSprint(const Sprint& sprint) const;
    // Проверяет уникальность контрольной точки, принадлежность задач и допустимость дневного бюджета.
    void validateMilestone(const Milestone& milestone) const;

    std::string id_;
    std::string name_;
    DevelopmentTeam team_;
    std::unique_ptr<Backlog> backlog_;
    std::unique_ptr<GameDesign> design_;
    std::unique_ptr<AssetCatalog> assetCatalog_;
    std::unique_ptr<BuildPipeline> pipeline_;
    std::unique_ptr<BugTracker> bugTracker_;
    std::vector<std::unique_ptr<Sprint>> sprints_;
    std::vector<std::unique_ptr<Milestone>> milestones_;
    std::map<std::string, std::unique_ptr<ReleaseChannel>> releaseChannels_;
};

} // namespace gamedev
