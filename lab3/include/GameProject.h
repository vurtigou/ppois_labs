#pragma once

#include "DevelopmentTeam.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace gamedev {

class AssetCatalog;
class Backlog;
class BugTracker;
class BuildPipeline;
class GameDesign;
class Milestone;
class ReleaseCandidate;
class ReleaseChannel;
class Sprint;
enum class BugSeverity;
enum class TaskPriority;

class GameProject {
public:
    struct Limits {
        std::size_t minimumReviewers{};
        std::map<TaskPriority, int> priorityWeights;
        std::set<std::string> allowedAssetFormats;
        std::uint64_t maxTotalAssetBytes{};
        std::uint64_t maxTextureMemoryBytes{};
        std::uint64_t maxAudioBytes{};
        std::map<std::string, std::uint64_t> formatByteCaps;
        std::uint64_t buildCacheBytes{};
        std::set<BugSeverity> blockingSeverities;
        std::map<BugSeverity, int> severityWeights;
    };

    struct MilestonePlan {
        std::chrono::sys_days finishDate;
        std::vector<std::string> criticalTaskIds;
    };

    struct ReleaseReadiness {
        std::string buildId;
        std::vector<std::string> unfinishedTaskIds;
        bool gatesPassed;

        bool ready() const noexcept;
    };

    GameProject(std::string id, std::string name, const Limits& projectLimits);
    ~GameProject();
    GameProject(const GameProject&) = delete;
    GameProject& operator=(const GameProject&) = delete;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    DevelopmentTeam& team() noexcept;
    Backlog& backlog() noexcept;
    GameDesign& design() noexcept;
    AssetCatalog& assetCatalog() noexcept;
    BuildPipeline& pipeline() noexcept;
    BugTracker& bugTracker() noexcept;

    Sprint& startSprint(const Sprint& sprint, const std::vector<std::string>& taskIds);
    MilestonePlan planMilestone(const Milestone& milestone);
    ReleaseReadiness checkReleaseReadiness(const Milestone& milestone, const ReleaseCandidate& candidate) const;

private:
    const Milestone* findMilestone(std::string_view milestoneId) const;
    void validateSprint(const Sprint& sprint) const;
    void validateMilestone(const Milestone& milestone) const;

    std::string id_;
    std::string name_;
    DevelopmentTeam team_;
    std::unique_ptr<Backlog> backlog_;
    std::unique_ptr<GameDesign> design_;
    std::unique_ptr<AssetCatalog> assetCatalog_;
    std::unique_ptr<BuildPipeline> pipeline_;
    std::unique_ptr<BugTracker> bugTracker_;
    std::vector<std::unique_ptr<Sprint>> sprints_;
    std::vector<std::unique_ptr<Milestone>> milestones_;
    std::map<std::string, std::unique_ptr<ReleaseChannel>> releaseChannels_;
};

} // namespace gamedev
