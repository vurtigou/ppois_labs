#include "ReleaseChannel.h"

#include "BugTracker.h"
#include "GameBuild.h"
#include "ReleaseCandidate.h"
#include "exceptions.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>

namespace gamedev {
namespace {

constexpr int fullExposure = 100;

std::vector<std::uint64_t> versionParts(std::string_view version)
{
    std::vector<std::uint64_t> parts;
    while (!version.empty()) {
        const auto dot = version.find('.');
        const auto component = version.substr(0, dot);
        std::uint64_t number{};
        const auto end = component.data() + component.size();
        const auto result = std::from_chars(component.data(), end, number);
        if (component.empty() || result.ec != std::errc{} || result.ptr != end) {
            throw ReleaseBlockedError("Release versions require dot-separated nonnegative integers");
        }
        parts.push_back(number);
        if (dot == std::string_view::npos) {
            break;
        }
        version.remove_prefix(dot + 1);
        if (version.empty()) {
            throw ReleaseBlockedError("A release version cannot end with an empty component");
        }
    }
    while (parts.size() > 1 && parts.back() == 0) {
        parts.pop_back();
    }
    return parts;
}

} // namespace

ReleaseChannel::ReleaseChannel(
    std::string id, std::string projectId, std::string name, int maxInitialShare,
    int rolloutStepPercent, double maxErrorRate, int minSampleSize)
    : id_(std::move(id)),
      projectId_(std::move(projectId)),
      name_(std::move(name)),
      maxInitialShare_(maxInitialShare),
      rolloutStepPercent_(rolloutStepPercent),
      maxErrorRate_(maxErrorRate),
      minSampleSize_(minSampleSize)
{
    if (id_.empty() || projectId_.empty() || name_.empty()) {
        throw ProjectConflictError("A release channel requires its own ID, project ID and name");
    }
    if (maxInitialShare_ <= 0 || maxInitialShare_ > fullExposure || rolloutStepPercent_ <= 0 ||
        rolloutStepPercent_ > fullExposure || !std::isfinite(maxErrorRate_) || maxErrorRate_ < 0.0 ||
        maxErrorRate_ > 1.0 || minSampleSize_ <= 0) {
        throw RolloutSampleError("The channel release policy contains invalid limits");
    }
}

const std::string& ReleaseChannel::id() const noexcept { return id_; }

const std::string& ReleaseChannel::projectId() const noexcept { return projectId_; }

const std::string& ReleaseChannel::name() const noexcept { return name_; }

const std::shared_ptr<const ReleaseCandidate>& ReleaseChannel::stableCandidate() const noexcept { return stableCandidate_; }

const std::vector<std::shared_ptr<const ReleaseCandidate>>& ReleaseChannel::history() const noexcept { return history_; }

const std::optional<ReleaseRollout>& ReleaseChannel::rollout() const noexcept { return rollout_; }

void ReleaseChannel::publishCandidate(ReleaseCandidate& candidate, const BugTracker& tracker,
                                      const PerformanceBudget& budget, int initialPercent)
{
    if (candidate.build().projectId() != projectId_ || tracker.projectId() != projectId_) {
        throw ProjectConflictError("The candidate and bug tracker must belong to the release channel's project");
    }
    const auto version = versionParts(candidate.version());
    if (hasPendingRollout() || initialPercent <= 0 || initialPercent > maxInitialShare_ ||
        (stableCandidate_ && version <= versionParts(stableCandidate_->version()))) {
        throw ReleaseBlockedError("Publication requires a newer version, an available channel and an allowed initial share");
    }
    candidate.evaluateCandidate(tracker, budget);
    if (!candidate.passedReleaseGates()) {
        throw ReleaseBlockedError("The release candidate does not pass all mandatory gates");
    }
    if (initialPercent == fullExposure) {
        reserveHistory();
    }
    auto frozen = std::make_shared<const ReleaseCandidate>(candidate);
    rollout_.emplace(std::move(frozen), initialPercent, rolloutStepPercent_, maxErrorRate_, minSampleSize_);
    if (rollout_->status() == RolloutStatus::Completed) {
        promoteRollout();
    }
}

RolloutStatus ReleaseChannel::applyRolloutObservations(int errorCount, int observationCount)
{
    if (!rollout_ || rollout_->status() != RolloutStatus::Active) {
        throw ReleaseBlockedError("There is no active rollout for the observation sample");
    }
    reserveHistory();
    const auto status = rollout_->advanceRollout(errorCount, observationCount);
    if (status == RolloutStatus::Completed) {
        promoteRollout();
    }
    return status;
}

void ReleaseChannel::rollbackChannel()
{
    if (hasPendingRollout()) {
        if (!stableCandidate_) {
            throw ReleaseBlockedError("There is no stable release to restore");
        }
        rollout_->cancel();
        return;
    }
    if (history_.empty()) {
        throw ReleaseBlockedError("There is no previous stable release in channel history");
    }
    stableCandidate_ = history_.back();
    history_.pop_back();
    rollout_.reset();
}

bool ReleaseChannel::hasPendingRollout() const noexcept
{
    return rollout_ && (rollout_->status() == RolloutStatus::Active || rollout_->status() == RolloutStatus::Paused);
}

void ReleaseChannel::reserveHistory()
{
    if (stableCandidate_) {
        history_.reserve(history_.size() + 1);
    }
}

void ReleaseChannel::promoteRollout()
{
    if (stableCandidate_) {
        history_.push_back(stableCandidate_);
    }
    stableCandidate_ = rollout_->candidate();
}

} // namespace gamedev
