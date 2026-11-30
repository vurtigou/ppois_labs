#include "RewardTable.h"

#include "exceptions.h"

#include <limits>
#include <random>
#include <utility>

namespace gamedev {
namespace {

std::uint64_t drawIndex(std::uint64_t seed, std::uint64_t upperBound)
{
    std::mt19937_64 engine(seed);
    // Reject the partial range so that every ticket has the same probability.
    const auto threshold = (std::uint64_t{0} - upperBound) % upperBound;
    auto sample = engine();
    while (sample < threshold) {
        sample = engine();
    }
    return sample % upperBound;
}

} // namespace

RewardTable::RewardTable(
    std::string id, std::map<std::string, int> weights, Quantities quantities, std::set<std::string> guaranteedRewardIds)
    : id_(std::move(id)),
      weights_(std::move(weights)),
      quantities_(std::move(quantities)),
      guaranteedRewardIds_(std::move(guaranteedRewardIds))
{
    validate();
}

const std::string& RewardTable::id() const noexcept { return id_; }

const std::map<std::string, int>& RewardTable::weights() const noexcept { return weights_; }

const RewardTable::Quantities& RewardTable::quantities() const noexcept { return quantities_; }

const std::set<std::string>& RewardTable::guaranteedRewardIds() const noexcept { return guaranteedRewardIds_; }

RewardTable::Quantities RewardTable::rollRewards(std::uint64_t seed) const
{
    Quantities rewards;
    for (const auto& id : guaranteedRewardIds_) {
        rewards.emplace(id, quantities_.at(id));
    }
    const auto total = totalWeight();
    if (total > 0) {
        auto index = drawIndex(seed, total);
        for (const auto& [id, weight] : weights_) {
            const auto tickets = static_cast<std::uint64_t>(weight);
            if (index < tickets) {
                rewards.try_emplace(id, quantities_.at(id));
                break;
            }
            index -= tickets;
        }
    }
    return rewards;
}

double RewardTable::expectedQuantity(const std::string& rewardId) const
{
    if (guaranteedRewardIds_.contains(rewardId)) {
        return quantities_.at(rewardId);
    }
    const auto weighted = weights_.find(rewardId);
    if (weighted == weights_.end() || weighted->second == 0) {
        return 0.0;
    }
    return static_cast<double>(quantities_.at(rewardId)) * weighted->second / static_cast<double>(totalWeight());
}

std::uint64_t RewardTable::totalWeight() const
{
    std::uint64_t total = 0;
    for (const auto& entry : weights_) {
        const auto tickets = static_cast<std::uint64_t>(entry.second);
        if (tickets > std::numeric_limits<std::uint64_t>::max() - total) {
            throw QuestRewardError("The reward weights exceed the supported range");
        }
        total += tickets;
    }
    return total;
}

void RewardTable::validate() const
{
    if (id_.empty()) {
        throw QuestRewardError("A reward table requires an ID");
    }
    for (const auto& [id, quantity] : quantities_) {
        if (id.empty() || quantity <= 0) {
            throw QuestRewardError("All configured rewards require an identity and a positive quantity");
        }
    }
    for (const auto& [id, weight] : weights_) {
        if (weight < 0 || !quantities_.contains(id)) {
            throw QuestRewardError("A weighted reward requires a nonnegative weight and a configured quantity");
        }
    }
    for (const auto& id : guaranteedRewardIds_) {
        if (!quantities_.contains(id)) {
            throw QuestRewardError("A guaranteed reward requires a configured quantity");
        }
    }
}

} // namespace gamedev
