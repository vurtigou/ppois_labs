#pragma once

#include <chrono>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <string_view>

namespace gamedev {

class DevTask;
class GameStudio;
class Sprint;
class WorkLog;

enum class Skill {
    Programming,
    GameDesign,
    Art,
    Audio,
    QualityAssurance,
};

// Хранит навыки сотрудника и считает, сколько часов у него свободно для новых задач.
class TeamMember : public std::enable_shared_from_this<TeamMember> {
public:
    struct ProjectAllocation {
        std::string_view projectId;
        int weeklyHours;
    };

    // Создаёт сотрудника с набором навыков и личным недельным лимитом рабочих часов.
    TeamMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours);
    // Запрещает создание копии сотрудника.
    TeamMember(const TeamMember&) = delete;
    // Запрещает копирующее присваивание для сотрудника.
    TeamMember& operator=(const TeamMember&) = delete;

    // Возвращает идентификатор сотрудника.
    const std::string& id() const noexcept;
    // Возвращает имя сотрудника.
    const std::string& name() const noexcept;
    // Возвращает личный недельный лимит рабочих часов сотрудника.
    int weeklyCapacityHours() const noexcept;
    // Проверяет, владеет ли сотрудник указанным навыком.
    bool hasSkill(Skill skill) const;

    // Вычисляет свободные часы сотрудника на неделю с учётом личного лимита, выделения проекту и занятости.
    std::int64_t freeHours(const ProjectAllocation& projectAllocation, std::chrono::sys_days week) const;
    // Резервирует часы сотрудника на указанную неделю и назначает его исполнителем задачи.
    void bookTask(
        const std::shared_ptr<DevTask>& task, const ProjectAllocation& projectAllocation, std::chrono::sys_days week);

private:
    friend class GameStudio;
    friend class Sprint;
    friend class WorkLog;

    using TaskReference = std::weak_ptr<DevTask>;

    // Находит наибольшее число часов, занятых активными задачами проекта за одну неделю.
    std::int64_t peakCommittedHours(std::string_view projectId) const;
    // Снимает задачу с учёта сотрудника, если связь с ней больше не нужна для истории работы.
    void releaseTask(const std::shared_ptr<DevTask>& task) noexcept;

    std::string id_;
    std::string name_;
    std::set<Skill> skills_;
    int weeklyCapacityHours_;
    std::set<TaskReference, std::owner_less<>> committedTasks_;
};

} // namespace gamedev
