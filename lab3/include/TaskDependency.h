#pragma once

#include <chrono>
#include <memory>

namespace gamedev {

class DevTask;

// Задаёт, какую задачу нужно закончить первой и сколько дней ждать после её завершения.
class TaskDependency {
public:
    // Связывает две задачи одного проекта и задаёт задержку после завершения предшественника.
    TaskDependency(std::shared_ptr<const DevTask> predecessor, const std::shared_ptr<const DevTask>& successor, int lagDays);

    // Возвращает задачу, завершения которой ожидает зависимая задача.
    const std::shared_ptr<const DevTask>& predecessor() const noexcept;
    // Возвращает указатель на зависимую задачу, если она ещё существует.
    std::shared_ptr<const DevTask> successor() const noexcept;
    // Возвращает число дней ожидания после завершения предшественника.
    int lagDays() const noexcept;

    // Прибавляет задержку к дате завершения предшественника и возвращает самую раннюю дату старта.
    std::chrono::sys_days earliestStart(std::chrono::sys_days finishForecast) const noexcept;
    // Проверяет, мешает ли незавершённый предшественник или оставшаяся задержка начать задачу в указанную дату.
    bool blocksStart(std::chrono::sys_days onDate) const noexcept;

private:
    std::shared_ptr<const DevTask> predecessor_;
    std::weak_ptr<const DevTask> successor_;
    int lagDays_;
};

} // namespace gamedev
