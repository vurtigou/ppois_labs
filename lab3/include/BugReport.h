#pragma once

#include "GameTestCase.h"

#include <memory>
#include <string>

namespace gamedev {

class DevTask;
class GameBuild;
class TestResult;
class TestRun;

enum class BugSeverity { Minor, Major, Critical, Blocker };
enum class BugStatus { Open, FixInProgress, Verified };

// Связывает ошибку с тестом и задачей исправления и отслеживает повторное появление ошибки.
class BugReport {
public:
    // Открывает отчёт о дефекте и связывает его со сборкой обнаружения и регрессионным тестом.
    BugReport(std::string id, std::string title, BugSeverity severity, std::shared_ptr<const GameBuild> openedOnBuild,
              GameTestCase regressionCase);
    // Запрещает создание копии дефекта.
    BugReport(const BugReport&) = delete;
    // Запрещает копирующее присваивание для дефекта.
    BugReport& operator=(const BugReport&) = delete;

    // Возвращает идентификатор дефекта.
    const std::string& id() const noexcept;
    // Возвращает заголовок дефекта.
    const std::string& title() const noexcept;
    // Возвращает степень серьёзности дефекта.
    BugSeverity severity() const noexcept;
    // Возвращает текущее состояние дефекта.
    BugStatus status() const noexcept;
    // Возвращает сборку, на которой обнаружен дефект.
    const GameBuild& openedOnBuild() const noexcept;
    // Возвращает тест, по которому проверяют исправление дефекта.
    const GameTestCase& regressionCase() const noexcept;
    // Возвращает указатель на задачу исправления, если она назначена.
    const std::shared_ptr<const DevTask>& fixTask() const noexcept;
    // Возвращает указатель на сборку, на которой подтверждено исправление, если такая сборка есть.
    const std::shared_ptr<const GameBuild>& verifiedBuild() const noexcept;

    // Связывает открытый дефект с задачей исправления своего проекта и отмечает начало исправления.
    void attachFixTask(std::shared_ptr<const DevTask> task);
    // Проверяет завершение задачи и успешный регрессионный тест на новой сборке, затем отмечает дефект исправленным.
    void verifyFix(const TestRun& run);
    // Повторно открывает подтверждённый дефект, если его тест снова провалился на более новой сборке.
    bool reopenOnRegression(const TestRun& run);

private:
    // Находит в завершённом прогоне своего проекта результат с той же спецификацией регрессионного теста.
    const TestResult& regressionResult(const TestRun& run) const;

    std::string id_;
    std::string title_;
    BugSeverity severity_;
    BugStatus status_{BugStatus::Open};
    std::shared_ptr<const GameBuild> openedOnBuild_;
    GameTestCase regressionCase_;
    std::shared_ptr<const DevTask> fixTask_;
    std::shared_ptr<const GameBuild> verifiedBuild_;
};

} // namespace gamedev
