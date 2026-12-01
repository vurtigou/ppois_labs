#pragma once

#include "AssetRevision.h"
#include "BuildProfile.h"
#include "SourceRevision.h"

#include <map>
#include <set>
#include <string>

namespace gamedev {

class AssetCatalog;
class GameDesign;

enum class BuildMetric {
    AssetBytes, TextureMemoryBytes, AudioBytes, LevelCount, SceneObjectCount,
    FramesPerSecond, LoadTimeMs, MemoryBytes, DrawCalls,
};

class BuildManifest {
public:
    using Metrics = std::map<BuildMetric, double>;

    struct Difference {
        SourceRevision::FileDiff sourceFiles;
        bool sourceRevisionChanged;
        bool profileChanged;
        bool designChanged;
        std::set<std::string> addedAssets;
        std::set<std::string> removedAssets;
        std::set<std::string> modifiedAssets;
        std::set<BuildMetric> changedMetrics;
    };

    BuildManifest(std::string projectId,
                  SourceRevision source,
                  BuildProfile profile,
                  int designVersion,
                  AssetRevision::Bytes designSnapshot,
                  AssetRevision::Selection assetVersions,
                  Metrics metrics);

    const std::string& projectId() const noexcept;
    const SourceRevision& source() const noexcept;
    const BuildProfile& profile() const noexcept;
    int designVersion() const noexcept;
    const std::string& designHash() const noexcept;
    const AssetRevision::Bytes& designSnapshot() const noexcept;
    const AssetRevision::Selection& assetVersions() const noexcept;
    const Metrics& metrics() const noexcept;

    static BuildManifest capture(const SourceRevision& source, const BuildProfile& profile,
                                 const GameDesign& design, const AssetCatalog& catalog);
    std::string calculateBuildKey() const;
    Difference diffManifest(const BuildManifest& previous) const;
    AssetRevision::Bytes makePackage() const;
    bool verifySnapshot() const;

private:
    AssetRevision::Bytes serializeMetadata() const;

    std::string projectId_;
    SourceRevision source_;
    BuildProfile profile_;
    int designVersion_;
    std::string designHash_;
    AssetRevision::Bytes designSnapshot_;
    AssetRevision::Selection assetVersions_;
    Metrics metrics_;
};

} // namespace gamedev
