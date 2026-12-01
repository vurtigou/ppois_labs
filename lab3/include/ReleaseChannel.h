#pragma once

#include "ReleaseRollout.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class PerformanceBudget;
class ReleaseCandidate;

class ReleaseChannel {
public:
    ReleaseChannel(std::string id, std::string projectId, std::string name, int maxInitialShare,
                   int rolloutStepPercent, double maxErrorRate, int minSampleSize);

    const std::string& id() const noexcept;
    const std::string& projectId() const noexcept;
    const std::string& name() const noexcept;
    const std::shared_ptr<const ReleaseCandidate>& stableCandidate() const noexcept;
    const std::vector<std::shared_ptr<const ReleaseCandidate>>& history() const noexcept;
    const std::optional<ReleaseRollout>& rollout() const noexcept;

    void publishCandidate(ReleaseCandidate& candidate, const BugTracker& tracker,
                          const PerformanceBudget& budget, int initialPercent);
    RolloutStatus applyRolloutObservations(int errorCount, int observationCount);
    void rollbackChannel();

private:
    bool hasPendingRollout() const noexcept;
    void reserveHistory();
    void promoteRollout();

    std::string id_;
    std::string projectId_;
    std::string name_;
    std::shared_ptr<const ReleaseCandidate> stableCandidate_;
    std::vector<std::shared_ptr<const ReleaseCandidate>> history_;
    std::optional<ReleaseRollout> rollout_;
    int maxInitialShare_;
    int rolloutStepPercent_;
    double maxErrorRate_;
    int minSampleSize_;
};

} // namespace gamedev
