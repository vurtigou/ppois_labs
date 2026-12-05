#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class DevTask;
class GameStudio;
class TeamMember;

// Подбирает исполнителей и проверяющих по навыкам и свободным часам.
class DevelopmentTeam {
public:
    // Создаёт команду проекта и задаёт минимальное число проверяющих для задачи.
    DevelopmentTeam(std::string id, std::string name, std::size_t minimumReviewers);
    // Запрещает создание копии команды.
    DevelopmentTeam(const DevelopmentTeam&) = delete;
    // Запрещает копирующее присваивание для команды.
    DevelopmentTeam& operator=(const DevelopmentTeam&) = delete;

    // Выбирает подходящего по навыку и свободным часам исполнителя и назначает ему задачу на неделю.
    std::shared_ptr<TeamMember> assignTask(const std::shared_ptr<DevTask>& task, std::chrono::sys_days week);
    // Подбирает проверяющих с нужным навыком и свободным временем, исключая исполнителя, и сохраняет их в задаче.
    std::vector<std::shared_ptr<TeamMember>> chooseReviewers(DevTask& task, std::chrono::sys_days week) const;

    // Суммирует недельные часы, выделенные участникам команды на этот проект.
    std::int64_t weeklyCapacity() const noexcept;

private:
    friend class GameStudio;

    using Allocations = std::map<std::shared_ptr<TeamMember>, int, std::owner_less<>>;

    std::string id_;
    std::string name_;
    Allocations allocations_;
    std::size_t minimumReviewers_;
};

} // namespace gamedev
