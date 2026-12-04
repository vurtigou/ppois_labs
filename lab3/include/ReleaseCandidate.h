#pragma once

#include "ReleaseGate.h"

#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class GameBuild;

enum class CandidateStatus { Pending, Approved, Rejected };

// Хранит предложенную к выпуску сборку, номер версии и результаты проверок.
class ReleaseCandidate {
public:
    // Создаёт кандидата на выпуск из сборки, номера версии и набора правил допуска.
    ReleaseCandidate(std::string id, std::string version, std::shared_ptr<const GameBuild> build,
                     std::vector<ReleaseGate> gates);

    // Возвращает идентификатор кандидата на выпуск.
    const std::string& id() const noexcept;
    // Возвращает обозначение версии, предлагаемой к выпуску.
    const std::string& version() const noexcept;
    // Возвращает сборку, предлагаемую к выпуску.
    const GameBuild& build() const noexcept;
    // Возвращает тестовые прогоны, приложенные к кандидату.
    const std::vector<TestRun>& runs() const noexcept;
    // Возвращает правила допуска кандидата к выпуску.
    const std::vector<ReleaseGate>& gates() const noexcept;
    // Возвращает текущее состояние кандидата на выпуск.
    CandidateStatus status() const noexcept;
    // Показывает, одобрен ли кандидат по итогам последней оценки условий выпуска.
    bool passedReleaseGates() const noexcept;

    // Добавляет завершённый тестовый прогон этой сборки и возвращает кандидата в состояние ожидания проверки.
    void attachEvidence(const TestRun& run);
    // Проверяет все условия допуска, возвращает результаты и отмечает кандидата как одобренного или отклонённого.
    std::vector<ReleaseGate::Assessment> evaluateCandidate(const BugTracker& tracker, const PerformanceBudget& budget);

private:
    std::string id_;
    std::string version_;
    std::shared_ptr<const GameBuild> build_;
    std::vector<TestRun> runs_;
    std::vector<ReleaseGate> gates_;
    CandidateStatus status_{CandidateStatus::Pending};
};

} // namespace gamedev
