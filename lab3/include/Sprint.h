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

class Sprint {
public:
    struct Forecast {
        double remainingHours;
        double overrunHours;
        std::int64_t unallocatedHours;
    };

    Sprint(std::string id, std::chrono::sys_days startsAt, std::chrono::sys_days endsAt, int capacityHours);
    Sprint(const Sprint&) = delete;
    Sprint& operator=(const Sprint&) = delete;

    const std::string& id() const noexcept;
    const std::vector<std::shared_ptr<DevTask>>& tasks() const noexcept;
    std::optional<std::chrono::sys_days> completedAt() const noexcept;

    Forecast forecastHours() const;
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
