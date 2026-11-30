#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace gamedev {

class RewardTable {
public:
    using Quantities = std::map<std::string, int>;

    RewardTable(std::string id,
                std::map<std::string, int> weights,
                Quantities quantities,
                std::set<std::string> guaranteedRewardIds = {});

    const std::string& id() const noexcept;
    const std::map<std::string, int>& weights() const noexcept;
    const Quantities& quantities() const noexcept;
    const std::set<std::string>& guaranteedRewardIds() const noexcept;

    Quantities rollRewards(std::uint64_t seed) const;
    double expectedQuantity(const std::string& rewardId) const;

private:
    std::uint64_t totalWeight() const;
    void validate() const;

    std::string id_;
    std::map<std::string, int> weights_;
    Quantities quantities_;
    std::set<std::string> guaranteedRewardIds_;
};

} // namespace gamedev
