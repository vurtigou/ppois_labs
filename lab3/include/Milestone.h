#pragma once

#include <chrono>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class DevTask;

class Milestone {
public:
    struct Forecast {
        std::chrono::sys_days finishDate;
        std::vector<std::string> criticalTaskIds;
    };

    Milestone(std::string id,
              std::string name,
              std::chrono::sys_days deadline,
              std::set<std::shared_ptr<DevTask>> requiredTasks,
              std::chrono::sys_days baselineStart,
              int workHoursPerDay);

    const std::string& id() const noexcept;
    const std::set<std::shared_ptr<DevTask>>& requiredTasks() const noexcept;
    int workHoursPerDay() const noexcept;

    Forecast forecastFinish() const;
    std::chrono::days deadlineSlackDays() const;

private:
    std::string id_;
    std::string name_;
    std::chrono::sys_days deadline_;
    std::set<std::shared_ptr<DevTask>> requiredTasks_;
    std::chrono::sys_days baselineStart_;
    int workHoursPerDay_;
};

} // namespace gamedev
