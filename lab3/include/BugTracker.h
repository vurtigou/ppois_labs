#pragma once

#include "BugReport.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class TestRun;

// Ведёт список ошибок и находит те, которые блокируют выпуск сборки.
class BugTracker {
public:
    // Создаёт реестр дефектов проекта с правилами отбора и сортировки ошибок, блокирующих выпуск.
    BugTracker(std::string projectId, std::set<BugSeverity> blockingSeverities, std::map<BugSeverity, int> severityWeights);
    // Запрещает создание копии реестра дефектов.
    BugTracker(const BugTracker&) = delete;
    // Запрещает копирующее присваивание для реестра дефектов.
    BugTracker& operator=(const BugTracker&) = delete;

    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает число зарегистрированных дефектов.
    std::size_t reportCount() const noexcept;

    // По проваленному тесту находит существующий отчёт о дефекте или создаёт новый.
    std::shared_ptr<BugReport> fileFromFailure(const TestRun& run, const std::string& caseId, BugSeverity severity, std::string bugId);
    // Отбирает дефекты, блокирующие выпуск указанной сборки, и сортирует их с учётом серьёзности.
    std::vector<std::shared_ptr<const BugReport>> findReleaseBlockers(const GameBuild& build) const;

private:
    // Возвращает настроенный вес серьёзности дефекта или числовое значение этой степени серьёзности.
    int weight(BugSeverity severity) const noexcept;

    std::string projectId_;
    std::map<std::string, std::shared_ptr<BugReport>> reports_;
    std::set<BugSeverity> blockingSeverities_;
    std::map<BugSeverity, int> severityWeights_;
};

} // namespace gamedev
