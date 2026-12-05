#include "QuestObjective.h"

#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

QuestObjective::QuestObjective(std::string id,
                               EventType eventType,
                               std::shared_ptr<const LevelZone> zone,
                               int requiredCount,
                               std::set<std::string> prerequisiteIds)
    : id_(std::move(id)),
      eventType_(eventType),
      zone_(std::move(zone)),
      requiredCount_(requiredCount),
      prerequisiteIds_(std::move(prerequisiteIds))
{
    if (id_.empty() || !zone_ || requiredCount_ <= 0 || prerequisiteIds_.contains("")) {
        throw QuestRewardError("A quest objective requires an identity, a zone and valid objective requirements");
    }
}

const std::string& QuestObjective::id() const noexcept { return id_; }

EventType QuestObjective::eventType() const noexcept { return eventType_; }

const LevelZone& QuestObjective::zone() const noexcept { return *zone_; }

int QuestObjective::requiredCount() const noexcept { return requiredCount_; }

int QuestObjective::progressCount() const noexcept { return progressCount_; }

const std::set<std::string>& QuestObjective::prerequisiteIds() const noexcept { return prerequisiteIds_; }

int QuestObjective::acceptEvent(EventType eventType, const LevelZone& zone, int amount)
{
    if (amount < 0) {
        throw QuestRewardError("Quest progress cannot be negative");
    }
    if (eventType != eventType_ || &zone != zone_.get()) {
        return 0;
    }
    const auto accepted = std::min(amount, requiredCount_ - progressCount_);
    progressCount_ += accepted;
    return accepted;
}

QuestObjective::Remaining QuestObjective::remainingEvents(const std::set<std::string>& completedIds) const
{
    return {requiredCount_ - progressCount_, !std::ranges::includes(completedIds, prerequisiteIds_)};
}

} // namespace gamedev
