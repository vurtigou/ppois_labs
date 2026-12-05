#pragma once

#include "TaskDependency.h"
#include "WorkLog.h"

#include <chrono>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class DevelopmentTeam;
class Sprint;
class TeamMember;
enum class Skill;

enum class TaskPriority {
    Low,
    Normal,
    High,
    Urgent,
};

enum class TaskStatus {
    Ready,
    Assigned,
    InProgress,
    Done,
};

// Хранит оценку, срок и исполнителя задачи и управляет её состоянием от назначения до завершения.
class DevTask : public std::enable_shared_from_this<DevTask> {
public:
    // Создаёт готовую к назначению задачу с приоритетом, сроком, оценкой часов и требуемым навыком.
    DevTask(std::string id,
            std::string projectId,
            std::string title,
            TaskPriority priority,
            Skill requiredSkill,
            int estimatedHours,
            std::chrono::sys_days dueDate);
    // Запрещает создание копии задачи.
    DevTask(const DevTask&) = delete;
    // Запрещает копирующее присваивание для задачи.
    DevTask& operator=(const DevTask&) = delete;

    // Возвращает идентификатор задачи.
    const std::string& id() const noexcept;
    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает приоритет задачи.
    TaskPriority priority() const noexcept;
    // Возвращает навык, необходимый для задачи.
    Skill requiredSkill() const noexcept;
    // Возвращает оценку трудоёмкости задачи в часах.
    int estimatedHours() const noexcept;
    // Возвращает срок выполнения задачи.
    std::chrono::sys_days dueDate() const noexcept;
    // Возвращает неделю назначения, если задача запланирована.
    std::optional<std::chrono::sys_days> plannedWeek() const noexcept;
    // Возвращает текущее состояние задачи.
    TaskStatus status() const noexcept;
    // Возвращает дату завершения, если задача выполнена.
    std::optional<std::chrono::sys_days> completedOn() const noexcept;
    // Возвращает указатель на исполнителя, если он доступен.
    std::shared_ptr<TeamMember> assignee() const noexcept;
    // Возвращает идентификаторы выбранных проверяющих.
    const std::set<std::string>& reviewerIds() const noexcept;
    // Возвращает зависимости задачи от предшественников.
    const std::vector<TaskDependency>& dependencies() const noexcept;
    // Возвращает записи о фактически отработанном по задаче времени.
    const std::vector<WorkLog>& workLogs() const noexcept;

    // Добавляет задачу-предшественника с задержкой в днях и проверяет, что новая связь не создаёт цикл.
    void addPrerequisite(const std::shared_ptr<const DevTask>& prerequisite, int lagDays);
    // Проверяет условия начала работы и переводит назначенную задачу в работу с указанной даты.
    void startWork(std::chrono::sys_days onDate);
    // Сверяет подтверждения проверяющих и даты работы, затем помечает задачу выполненной.
    void completeTask(const std::set<std::string>& approvals, std::chrono::sys_days onDate);

private:
    friend class DevelopmentTeam;
    friend class Sprint;
    friend class TeamMember;
    friend class WorkLog;

    // Проверяет назначение исполнителя, дату начала и выполнение условий по предшественникам.
    void checkStartConditions(std::chrono::sys_days onDate) const;
    // Проверяет, начинали, завершали или записывали ли работу по задаче после указанной даты.
    bool hasActivityAfter(std::chrono::sys_days onDate) const;
    // Сохраняет исполнителя и неделю работы и переводит задачу в состояние назначенной.
    void assignTo(const std::shared_ptr<TeamMember>& member, std::chrono::sys_days week);
    // Сохраняет идентификаторы сотрудников, выбранных для проверки задачи.
    void setReviewerIds(std::set<std::string> reviewerIds) noexcept;
    // Сбрасывает текущее назначение и возвращает задачу в состояние готовности к планированию.
    void returnToBacklog() noexcept;

    std::string id_;
    std::string projectId_;
    std::string title_;
    TaskPriority priority_;
    Skill requiredSkill_;
    int estimatedHours_;
    std::chrono::sys_days dueDate_;
    std::optional<std::chrono::sys_days> plannedWeek_;
    TaskStatus status_{TaskStatus::Ready};
    std::optional<std::chrono::sys_days> startedOn_;
    std::optional<std::chrono::sys_days> completedOn_;
    std::weak_ptr<TeamMember> assignee_;
    // For an assigned task, nullopt means mandatory reviewers have yet to be selected.
    std::optional<std::set<std::string>> reviewerIds_;
    std::vector<TaskDependency> dependencies_;
    std::vector<WorkLog> workLogs_;
};

} // namespace gamedev
