#pragma once

#include "BuildManifest.h"

#include <chrono>
#include <optional>
#include <string>

namespace gamedev {

class BuildPipeline;

enum class BuildJobStatus { Queued, Running, Succeeded, Failed, Cancelled };
enum class BuildFailureReason { Integrity, InvalidProfile, PlatformLimit, TemporaryResourceFailure, InternalError };

// Хранит состояние заявки на сборку, её приоритет и сведения о попытках выполнения.
class BuildJob {
public:
    // Ставит задание в начальное состояние очереди и сохраняет манифест, приоритет и лимит попыток.
    BuildJob(std::string id, BuildManifest manifest, std::chrono::sys_seconds queuedAt, int priority, int maxAttempts);

    // Возвращает идентификатор задания сборки.
    const std::string& id() const noexcept;
    // Возвращает манифест с входными данными сборки.
    const BuildManifest& manifest() const noexcept;
    // Возвращает текущее состояние задания сборки.
    BuildJobStatus status() const noexcept;
    // Возвращает время постановки задания в очередь.
    std::chrono::sys_seconds queuedAt() const noexcept;
    // Возвращает приоритет задания сборки.
    int priority() const noexcept;
    // Возвращает число начатых попыток сборки.
    int attemptCount() const noexcept;
    // Возвращает допустимое число попыток сборки.
    int maxAttempts() const noexcept;
    // Возвращает время, с которого разрешена следующая попытка.
    std::chrono::sys_seconds nextAttemptAt() const noexcept;
    // Возвращает причину сбоя, если она зафиксирована.
    std::optional<BuildFailureReason> failureReason() const noexcept;

    // Проверяет, находится ли задание в очереди, наступило ли время запуска и остались ли попытки.
    bool isReady(std::chrono::sys_seconds now) const noexcept;
    // Переводит готовое задание в выполнение и увеличивает счётчик начатых попыток.
    void beginBuild(std::chrono::sys_seconds now);
    // Завершает текущую попытку успехом или сохраняет причину сбоя.
    void finishBuildAttempt(std::optional<BuildFailureReason> outcome);

private:
    friend class BuildPipeline;

    // Назначает новую попытку после временного сбоя, если лимит попыток ещё не исчерпан.
    void scheduleRetry(std::chrono::sys_seconds retryAt);
    // Переводит ожидающее в очереди задание в состояние отмены.
    void cancel();

    std::string id_;
    BuildManifest manifest_;
    BuildJobStatus status_{BuildJobStatus::Queued};
    std::chrono::sys_seconds queuedAt_;
    int priority_;
    int attemptCount_{};
    int maxAttempts_;
    std::chrono::sys_seconds nextAttemptAt_;
    std::optional<BuildFailureReason> failureReason_;
};

} // namespace gamedev
