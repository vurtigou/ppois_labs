#pragma once

#include <chrono>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class DevTask;

// Прогнозирует дату готовности результата по обязательным задачам и их зависимостям.
class Milestone {
public:
    struct Forecast {
        std::chrono::sys_days finishDate;
        std::vector<std::string> criticalTaskIds;
    };

    // Задаёт контрольную точку с обязательными задачами, сроком и дневным бюджетом часов.
    Milestone(std::string id,
              std::string name,
              std::chrono::sys_days deadline,
              std::set<std::shared_ptr<DevTask>> requiredTasks,
              std::chrono::sys_days baselineStart,
              int workHoursPerDay);

    // Возвращает идентификатор контрольной точки.
    const std::string& id() const noexcept;
    // Возвращает задачи, обязательные для достижения контрольной точки.
    const std::set<std::shared_ptr<DevTask>>& requiredTasks() const noexcept;
    // Возвращает дневной бюджет рабочих часов.
    int workHoursPerDay() const noexcept;

    // Рассчитывает дату завершения контрольной точки и цепочку зависимостей, определяющую этот срок.
    Forecast forecastFinish() const;
    // Вычисляет запас календарных дней между прогнозируемым завершением и крайним сроком.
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
