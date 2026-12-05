#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

class DevTask;
class TeamMember;

// Хранит фактический интервал работы сотрудника над задачей и считает часы по дням.
class WorkLog {
public:
    // Создаёт запись о времени, которое сотрудник потратил на задачу.
    WorkLog(std::string id,
            const std::shared_ptr<TeamMember>& member,
            const std::shared_ptr<DevTask>& task,
            std::chrono::sys_seconds startedAt,
            std::chrono::sys_seconds finishedAt);

    // Проверяет исполнителя, интервал и историю занятости, затем добавляет запись в журнал задачи.
    void postWork() const;
    // Разбивает рабочий интервал по календарным дням и подсчитывает часы за каждый день.
    std::map<std::chrono::sys_days, double> splitHoursByDay() const;

private:
    friend class DevTask;
    friend class TeamMember;

    // Проверяет, что задан идентификатор записи и начало работы предшествует её окончанию.
    void validateInterval() const;
    // Возвращает последний календарный день, в который попала часть записи о работе.
    std::chrono::sys_days lastWorkedDay() const noexcept;
    // Проверяет, есть ли у двух записей общее рабочее время.
    bool overlaps(const WorkLog& other) const noexcept;
    // Ищет в истории работы сотрудника повтор идентификатора записи или пересечение по времени.
    void validateMemberHistory(const TeamMember& member) const;

    std::string id_;
    std::weak_ptr<TeamMember> member_;
    std::weak_ptr<DevTask> task_;
    std::chrono::sys_seconds startedAt_;
    std::chrono::sys_seconds finishedAt_;
};

} // namespace gamedev
