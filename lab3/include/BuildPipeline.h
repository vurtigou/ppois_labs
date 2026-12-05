#pragma once

#include "BuildCache.h"
#include "BuildJob.h"
#include "GameBuild.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class AssetCatalog;
class GameDesign;

// Управляет очередью заданий, повторно использует файлы из кэша и сохраняет готовые сборки.
class BuildPipeline {
public:
    // Создаёт очередь сборок проекта и кэш артефактов заданного размера.
    BuildPipeline(std::string projectId, std::uint64_t cacheMaxBytes);
    // Запрещает создание копии конвейера сборки.
    BuildPipeline(const BuildPipeline&) = delete;
    // Запрещает копирующее присваивание для конвейера сборки.
    BuildPipeline& operator=(const BuildPipeline&) = delete;

    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает число заданий в очереди.
    std::size_t pendingJobCount() const noexcept;
    // Возвращает число заданий, сохранённых после сбоя.
    std::size_t failedJobCount() const noexcept;
    // Возвращает готовые сборки по их идентификаторам.
    const std::map<std::string, std::shared_ptr<const GameBuild>>& builds() const noexcept;
    // Возвращает кэш артефактов для чтения.
    const BuildCache& cache() const noexcept;

    // Формирует манифест и ставит задание на сборку в очередь с указанным приоритетом.
    std::shared_ptr<const BuildJob> queueBuild(const SourceRevision& source, const BuildProfile& profile,
                                               const GameDesign& design, const AssetCatalog& catalog, int priority,
                                               std::chrono::sys_seconds now, int maxAttempts = 3);
    // Запускает следующее готовое задание и возвращает сборку, если она создана.
    std::shared_ptr<const GameBuild> runNextBuild(std::chrono::sys_seconds now);
    // Планирует повторную попытку для известного конвейеру задания после сбоя.
    void rescheduleFailedJob(const BuildJob& job, std::chrono::sys_seconds retryAt);
    // Отменяет выбранное задание и удаляет его из очереди сборок.
    void cancelQueuedBuild(const BuildJob& job);

private:
    using Queue = std::vector<std::shared_ptr<BuildJob>>;

    // Ищет готовое к запуску задание с учётом приоритета и порядка очереди.
    Queue::iterator selectReadyJob(std::chrono::sys_seconds now);
    // Берёт файлы из кэша или формирует их из манифеста, затем создаёт сборку и проверяет её.
    std::shared_ptr<const GameBuild> buildArtifacts(const BuildJob& job, std::chrono::sys_seconds now);

    std::string projectId_;
    Queue pendingJobs_;
    std::map<std::string, std::shared_ptr<BuildJob>> failedJobs_;
    std::map<std::string, std::shared_ptr<const GameBuild>> builds_;
    BuildCache cache_;
};

} // namespace gamedev
