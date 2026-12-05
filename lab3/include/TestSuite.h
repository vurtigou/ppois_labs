#pragma once

#include "PerformanceBudget.h"
#include "TestRun.h"

#include <chrono>
#include <memory>
#include <set>
#include <string>

namespace gamedev {

// Хранит набор тестов и подбирает проверки для изменившейся сборки.
class TestSuite {
public:
    // Создаёт набор тестов с обязательными тегами и бюджетом производительности.
    TestSuite(std::string id, std::string name, std::set<std::string> requiredTags, PerformanceBudget budget);

    // Возвращает идентификатор набора тестов.
    const std::string& id() const noexcept;
    // Возвращает бюджет производительности для набора тестов.
    const PerformanceBudget& budget() const noexcept;
    // Возвращает зарегистрированные спецификации тестов по их идентификаторам.
    const TestRun::Cases& cases() const noexcept;
    // Добавляет в набор спецификацию теста с уникальным идентификатором.
    void registerCase(GameTestCase testCase);

    // Выбирает тесты с обязательными тегами и тесты, затронутые различиями между манифестами.
    std::set<std::string> selectTestsForChanges(const BuildManifest& currentManifest, const BuildManifest& previousManifest) const;
    // Создаёт прогон по выбранным тестам для сборки с подходящей платформой.
    TestRun planTestRun(std::shared_ptr<const GameBuild> build, const std::set<std::string>& caseIds,
                        std::string runId, std::chrono::sys_seconds now) const;

private:
    std::string id_;
    std::string name_;
    TestRun::Cases cases_;
    std::set<std::string> requiredTags_;
    PerformanceBudget budget_;
};

} // namespace gamedev
