#pragma once

#include "PerformanceBudget.h"
#include "TestRun.h"

#include <set>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class ReleaseCandidate;

// Проверяет, соблюдены ли условия допуска сборки к выпуску.
class ReleaseGate {
public:
    struct Coverage {
        std::set<std::string> missingCaseIds;
        std::set<std::string> failedCaseIds;
        double passRatio{};
    };

    struct Assessment {
        std::string gateId;
        bool buildIntact{};
        Coverage coverage;
        bool meetsPassRatio{};
        std::vector<std::string> blockingBugIds;
        bool performanceEvidenceValid{true};
        std::vector<PerformanceBudget::Violation> performanceViolations;

        // Проверяет, выполнены ли все условия допуска, отражённые в результате оценки.
        bool passed() const noexcept;
    };

    // Задаёт обязательные тесты, минимальную долю успеха и дополнительные условия допуска к выпуску.
    ReleaseGate(std::string id, std::set<std::string> requiredCaseIds, double minPassRatio,
                bool requireNoBlockingBugs, bool requirePerformanceBudget);

    // Возвращает идентификатор правила допуска.
    const std::string& id() const noexcept;
    // Возвращает итоги проверки тестов, ошибок, целостности и производительности сборки.
    Assessment assessGate(const ReleaseCandidate& candidate, const BugTracker& tracker, const PerformanceBudget& budget) const;
    // По последним замерам определяет долю успешных тестов и находит отсутствующие или проваленные обязательные тесты.
    Coverage inspectTestCoverage(const std::vector<TestRun>& runs) const;

private:
    std::string id_;
    std::set<std::string> requiredCaseIds_;
    double minPassRatio_;
    bool requireNoBlockingBugs_;
    bool requirePerformanceBudget_;
};

} // namespace gamedev
