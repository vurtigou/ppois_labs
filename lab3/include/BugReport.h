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

class BugReport {
public:
    BugReport(std::string id, std::string title, BugSeverity severity, std::shared_ptr<const GameBuild> openedOnBuild,
              GameTestCase regressionCase);
    BugReport(const BugReport&) = delete;
    BugReport& operator=(const BugReport&) = delete;

    const std::string& id() const noexcept;
    const std::string& title() const noexcept;
    BugSeverity severity() const noexcept;
    BugStatus status() const noexcept;
    const GameBuild& openedOnBuild() const noexcept;
    const GameTestCase& regressionCase() const noexcept;
    const std::shared_ptr<const DevTask>& fixTask() const noexcept;
    const std::shared_ptr<const GameBuild>& verifiedBuild() const noexcept;

    void attachFixTask(std::shared_ptr<const DevTask> task);
    void verifyFix(const TestRun& run);
    bool reopenOnRegression(const TestRun& run);

private:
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
