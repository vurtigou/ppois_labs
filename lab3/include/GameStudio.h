#pragma once

#include "GameProject.h"
#include "TeamMember.h"

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace gamedev {

// Хранит сотрудников и проекты студии и распределяет рабочие часы между играми.
class GameStudio {
public:
    struct WeeklyCapacity {
        int allocatedHours;
        int freeHours;
    };

    // Создаёт студию с заданными идентификатором и названием.
    GameStudio(std::string id, std::string name);
    // Запрещает создание копии студии.
    GameStudio(const GameStudio&) = delete;
    // Запрещает копирующее присваивание для студии.
    GameStudio& operator=(const GameStudio&) = delete;

    // Возвращает идентификатор студии.
    const std::string& id() const noexcept;
    // Возвращает название студии.
    const std::string& name() const noexcept;
    // Регистрирует сотрудника с уникальным идентификатором и возвращает ссылку на него.
    TeamMember& registerMember(std::string id, std::string name, std::set<Skill> skills, int weeklyCapacityHours);

    // Создаёт проект с указанными ограничениями, сохраняет его в студии и возвращает ссылку на него.
    GameProject& openProject(std::string projectId, std::string name, const GameProject::Limits& projectLimits);
    // Выделяет сотруднику часы на проект с учётом недельного лимита и уже назначенных задач.
    void allocateMember(GameProject& project, TeamMember& member, int weeklyHours);
    // Подсчитывает для каждого сотрудника часы, выделенные проектам, и свободный остаток.
    std::map<std::string, WeeklyCapacity> weeklyCapacityReport() const;
    // Проверяет и применяет новое распределение часов сотрудника между проектами студии.
    void rebalanceAllocations(TeamMember& member, const std::map<std::string, int>& hoursByProject);

private:
    // Находит зарегистрированный в студии экземпляр сотрудника или сообщает об ошибке.
    const std::shared_ptr<TeamMember>& registeredMember(const TeamMember& member) const;
    // Суммирует часы, выделенные сотруднику по всем проектам студии.
    std::int64_t allocatedHours(const std::shared_ptr<TeamMember>& member) const;
    // Проверяет, укладывается ли новое распределение в личный лимит и покрывает ли активные задачи.
    void validateRebalance(const TeamMember& member, const std::map<std::string, int>& hoursByProject) const;

    std::string id_;
    std::string name_;
    std::map<std::string, std::shared_ptr<TeamMember>> members_;
    std::map<std::string, std::unique_ptr<GameProject>> projects_;
};

} // namespace gamedev
