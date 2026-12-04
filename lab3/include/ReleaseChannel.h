#pragma once

#include "ReleaseRollout.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class PerformanceBudget;
class ReleaseCandidate;

// Хранит текущую стабильную версию и её историю и управляет выпуском и откатом.
class ReleaseChannel {
public:
    // Настраивает канал проекта и задаёт ограничения для поэтапного выпуска новых версий.
    ReleaseChannel(std::string id, std::string projectId, std::string name, int maxInitialShare,
                   int rolloutStepPercent, double maxErrorRate, int minSampleSize);

    // Возвращает идентификатор канала выпуска.
    const std::string& id() const noexcept;
    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает название канала выпуска.
    const std::string& name() const noexcept;
    // Возвращает текущую стабильную версию канала, если она есть.
    const std::shared_ptr<const ReleaseCandidate>& stableCandidate() const noexcept;
    // Возвращает историю предыдущих стабильных версий канала.
    const std::vector<std::shared_ptr<const ReleaseCandidate>>& history() const noexcept;
    // Возвращает сведения о поэтапном выпуске, если он создан.
    const std::optional<ReleaseRollout>& rollout() const noexcept;

    // Повторно проверяет кандидата и запускает выпуск новой версии для указанного процента аудитории.
    void publishCandidate(ReleaseCandidate& candidate, const BugTracker& tracker,
                          const PerformanceBudget& budget, int initialPercent);
    // Учитывает новую выборку ошибок и переводит версию в стабильную при достижении полного охвата.
    RolloutStatus applyRolloutObservations(int errorCount, int observationCount);
    // Отменяет незавершённый выпуск или восстанавливает предыдущую стабильную версию из истории.
    void rollbackChannel();

private:
    // Проверяет, есть ли в канале активный или приостановленный выпуск.
    bool hasPendingRollout() const noexcept;
    // Заранее выделяет место в истории канала для записи стабильной версии.
    void reserveHistory();
    // После завершения выпуска делает новую версию стабильной и сохраняет прежнюю в истории.
    void promoteRollout();

    std::string id_;
    std::string projectId_;
    std::string name_;
    std::shared_ptr<const ReleaseCandidate> stableCandidate_;
    std::vector<std::shared_ptr<const ReleaseCandidate>> history_;
    std::optional<ReleaseRollout> rollout_;
    int maxInitialShare_;
    int rolloutStepPercent_;
    double maxErrorRate_;
    int minSampleSize_;
};

} // namespace gamedev
