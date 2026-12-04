#pragma once

#include "DevTask.h"

#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

// Хранит задачи проекта, отбирает готовые к работе и резервирует задачи для спринтов.
class Backlog {
public:
    // Создаёт список задач проекта и задаёт веса приоритетов для их сортировки.
    Backlog(std::string projectId, std::map<TaskPriority, int> priorityWeights);

    // Добавляет в бэклог задачу своего проекта с уникальным идентификатором.
    void registerTask(const std::shared_ptr<DevTask>& task);
    // Ищет задачу в бэклоге по идентификатору и возвращает пустой указатель, если её нет.
    std::shared_ptr<DevTask> findTask(const std::string& taskId) const;

    // Отбирает доступные на дату задачи и сортирует их по весу приоритета, сроку и идентификатору.
    std::vector<std::shared_ptr<DevTask>> rankReadyTasks(std::chrono::sys_days onDate) const;
    // Проверяет зависимости и бюджет часов, затем резервирует выбранные задачи для спринта.
    std::vector<std::shared_ptr<DevTask>> reserveTasks(const std::vector<std::string>& taskIds, int capacityHours);
    // Снимает резервирование с указанных задач бэклога.
    void releaseTasks(const std::vector<std::shared_ptr<DevTask>>& tasks);

private:
    // Проверяет, что в бэклоге зарегистрирован именно переданный объект задачи.
    bool isRegistered(const DevTask& task) const;
    // Проверяет, можно ли выбрать задачу на указанную дату с учётом статуса, резервирования и предшественников.
    bool isReady(const DevTask& task, std::chrono::sys_days onDate) const;
    // Возвращает настроенный вес приоритета или ноль, если вес не задан.
    int weightFor(TaskPriority priority) const;
    // Проверяет доступность и уникальность задачи в запросе и возвращает её для резервирования.
    std::shared_ptr<DevTask> collectForReservation(const std::string& taskId, std::set<std::string>& requested) const;
    // Проверяет регистрацию предшественников и включение незавершённых предшественников в тот же набор задач.
    void validatePrerequisites(const DevTask& task, const std::set<std::string>& requestedIds) const;

    std::string projectId_;
    std::map<std::string, std::shared_ptr<DevTask>> tasks_;
    std::set<std::string> reservedTaskIds_;
    std::map<TaskPriority, int> priorityWeights_;
};

} // namespace gamedev
