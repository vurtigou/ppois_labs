#include "WorkLog.h"

#include "DevTask.h"
#include "TeamMember.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

WorkLog::WorkLog(std::string id,
                 const std::shared_ptr<TeamMember>& member,
                 const std::shared_ptr<DevTask>& task,
                 std::chrono::sys_seconds startedAt,
                 std::chrono::sys_seconds finishedAt)
    : id_(std::move(id)), member_(member), task_(task), startedAt_(startedAt), finishedAt_(finishedAt)
{
}

void WorkLog::postWork() const
{
    validateInterval();
    const auto member = member_.lock();
    const auto task = task_.lock();
    if (!member || !task || task->assignee() != member || task->status() != TaskStatus::InProgress) {
        throw InvalidWorkLogError("Only the current assignee can log work on an in-progress task");
    }
    if (!task->startedOn_ || std::chrono::floor<std::chrono::days>(startedAt_) < *task->startedOn_) {
        throw InvalidWorkLogError("Work cannot be logged before the task starts");
    }
    const auto sameId = [&](const WorkLog& entry) { return entry.id_ == id_; };
    if (std::ranges::any_of(task->workLogs_, sameId)) {
        throw InvalidWorkLogError("This task already contains a work log with that ID");
    }
    validateMemberHistory(*member);
    task->workLogs_.push_back(*this);
}

std::map<std::chrono::sys_days, double> WorkLog::splitHoursByDay() const
{
    validateInterval();
    std::map<std::chrono::sys_days, double> hours;
    const auto lastDay = lastWorkedDay();
    for (auto cursor = startedAt_; cursor < finishedAt_;) {
        const auto day = std::chrono::floor<std::chrono::days>(cursor);
        const auto stop = day == lastDay ? finishedAt_ : std::chrono::sys_seconds{day + std::chrono::days{1}};
        hours.emplace(day, std::chrono::duration<double, std::chrono::hours::period>{stop - cursor}.count());
        cursor = stop;
    }
    return hours;
}

void WorkLog::validateInterval() const
{
    if (id_.empty() || startedAt_ >= finishedAt_) {
        throw InvalidWorkLogError("A work log requires an ID and a positive time interval");
    }
}

std::chrono::sys_days WorkLog::lastWorkedDay() const noexcept
{
    return std::chrono::floor<std::chrono::days>(finishedAt_ - std::chrono::seconds{1});
}

bool WorkLog::overlaps(const WorkLog& other) const noexcept
{
    return startedAt_ < other.finishedAt_ && other.startedAt_ < finishedAt_;
}

void WorkLog::validateMemberHistory(const TeamMember& member) const
{
    const auto conflicts = [&](const WorkLog& entry) {
        return entry.member_.lock().get() == &member && (entry.id_ == id_ || overlaps(entry));
    };
    for (const auto& reference : member.committedTasks_) {
        const auto pastTask = reference.lock();
        if (pastTask && std::ranges::any_of(pastTask->workLogs_, conflicts)) {
            throw InvalidWorkLogError("This work log repeats an ID or overlaps work already recorded for this member");
        }
    }
}

} // namespace gamedev
