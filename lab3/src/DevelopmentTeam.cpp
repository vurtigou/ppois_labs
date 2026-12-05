#include "DevelopmentTeam.h"

#include "DevTask.h"
#include "TeamMember.h"
#include "exceptions.h"

#include <algorithm>
#include <set>
#include <string_view>
#include <utility>

namespace gamedev {
namespace {

struct AvailableMember {
    std::shared_ptr<TeamMember> member;
    std::int64_t freeHours{};
};

void verifyProject(const DevTask& task, std::string_view projectId)
{
    if (task.projectId() != projectId) {
        throw ProjectConflictError("The task belongs to a different project");
    }
}

bool isPreferred(const AvailableMember& left, const AvailableMember& right)
{
    if (left.freeHours != right.freeHours) {
        return left.freeHours > right.freeHours;
    }
    return left.member->id() < right.member->id();
}

} // namespace

DevelopmentTeam::DevelopmentTeam(std::string id, std::string name, std::size_t minimumReviewers)
    : id_(std::move(id)), name_(std::move(name)), minimumReviewers_(minimumReviewers)
{
    if (id_.empty() || name_.empty()) {
        throw ProjectConflictError("A development team requires an ID and name");
    }
}

std::shared_ptr<TeamMember> DevelopmentTeam::assignTask(const std::shared_ptr<DevTask>& task, std::chrono::sys_days week)
{
    if (!task) {
        throw ProjectConflictError("The task is missing");
    }
    verifyProject(*task, id_);
    if (task->status() != TaskStatus::Ready) {
        throw TaskTransitionError("Only a ready task can be assigned");
    }

    AvailableMember best;
    for (const auto& [member, hours] : allocations_) {
        const auto available = member->freeHours({id_, hours}, week);
        if (member->hasSkill(task->requiredSkill()) && available >= task->estimatedHours() &&
            (!best.member || isPreferred({member, available}, best))) {
            best = {member, available};
        }
    }
    if (!best.member) {
        throw CapacityExceededError("No team member has the skill and hours required by the task");
    }

    best.member->bookTask(task, {id_, allocations_.at(best.member)}, week);
    if (minimumReviewers_ != 0) {
        task->reviewerIds_.reset();
    }
    return best.member;
}

std::vector<std::shared_ptr<TeamMember>> DevelopmentTeam::chooseReviewers(DevTask& task, std::chrono::sys_days week) const
{
    verifyProject(task, id_);
    const auto assignee = task.assignee();
    if (!assignee || (task.status() != TaskStatus::Assigned && task.status() != TaskStatus::InProgress)) {
        throw TaskTransitionError("Reviewers can be selected for an assigned or in-progress task");
    }

    std::vector<AvailableMember> eligible;
    for (const auto& [member, hours] : allocations_) {
        const auto available = member->freeHours({id_, hours}, week);
        if (member != assignee && member->hasSkill(task.requiredSkill()) && available > 0) {
            eligible.push_back({member, available});
        }
    }
    if (eligible.size() < minimumReviewers_) {
        throw CapacityExceededError("Not enough reviewers with the required skill and available hours");
    }
    std::sort(eligible.begin(), eligible.end(), isPreferred);

    std::vector<std::shared_ptr<TeamMember>> reviewers;
    std::set<std::string> reviewerIds;
    for (std::size_t index = 0; index < minimumReviewers_; ++index) {
        const auto& member = eligible[index].member;
        reviewers.push_back(member);
        reviewerIds.insert(member->id());
    }
    task.setReviewerIds(std::move(reviewerIds));
    return reviewers;
}

std::int64_t DevelopmentTeam::weeklyCapacity() const noexcept
{
    std::int64_t capacity = 0;
    for (const auto& allocation : allocations_) {
        capacity += allocation.second;
    }
    return capacity;
}

} // namespace gamedev
