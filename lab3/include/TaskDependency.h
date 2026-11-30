#pragma once

#include <chrono>
#include <memory>

namespace gamedev {

class DevTask;

class TaskDependency {
public:
    TaskDependency(std::shared_ptr<const DevTask> predecessor, const std::shared_ptr<const DevTask>& successor, int lagDays);

    const std::shared_ptr<const DevTask>& predecessor() const noexcept;
    std::shared_ptr<const DevTask> successor() const noexcept;
    int lagDays() const noexcept;

    std::chrono::sys_days earliestStart(std::chrono::sys_days finishForecast) const noexcept;
    bool blocksStart(std::chrono::sys_days onDate) const noexcept;

private:
    std::shared_ptr<const DevTask> predecessor_;
    std::weak_ptr<const DevTask> successor_;
    int lagDays_;
};

} // namespace gamedev
