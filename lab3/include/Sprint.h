#pragma once

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gamedev {

class Backlog;
class DevTask;
class GameProject;

// Собирает задачи на заданный период и сравнивает бюджет часов с фактической работой.
class Sprint {
public:
    struct Forecast {
        double remainingHours;
        double overrunHours;
        std::int64_t unallocatedHours;
    };

    // Создаёт спринт с датами начала и конца и бюджетом рабочих часов.
    Sprint(std::string id, std::chrono::sys_days startsAt, std::chrono::sys_days endsAt, int capacityHours);
    // Запрещает создание копии спринта.
    Sprint(const Sprint&) = delete;
    // Запрещает копирующее присваивание для спринта.
    Sprint& operator=(const Sprint&) = delete;

    // Возвращает идентификатор спринта.
    const std::string& id() const noexcept;
    // Возвращает задачи, включённые в спринт.
    const std::vector<std::shared_ptr<DevTask>>& tasks() const noexcept;
    // Возвращает дату закрытия спринта, если он завершён.
    std::optional<std::chrono::sys_days> completedAt() const noexcept;

    // Рассчитывает оставшиеся трудозатраты, перерасход и нераспределённые часы спринта.
    Forecast forecastHours() const;
    // Снимает резервирование задач, возвращает незавершённые задачи в бэклог и фиксирует дату закрытия.
    void closeSprint(std::chrono::sys_days onDate, Backlog& backlog);

private:
    friend class GameProject;

    std::string id_;
    std::chrono::sys_days startsAt_;
    std::chrono::sys_days endsAt_;
    int capacityHours_;
    std::vector<std::shared_ptr<DevTask>> tasks_;
    std::optional<std::chrono::sys_days> completedAt_;
};

} // namespace gamedev
