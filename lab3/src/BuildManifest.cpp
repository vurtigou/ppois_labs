#include "BuildManifest.h"

#include "AssetCatalog.h"
#include "Encounter.h"
#include "EnemyArchetype.h"
#include "GameDesign.h"
#include "LevelZone.h"
#include "Prefab.h"
#include "Scene.h"
#include "exceptions.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace gamedev {
namespace {

using Bytes = AssetRevision::Bytes;
constexpr std::string_view packageFormat = "GAMEDEV-PACKAGE-1";
constexpr std::string_view snapshotFormat = "GAMEDEV-DESIGN-1";

class Writer {
public:
    void field(std::string_view text)
    {
        const auto prefix = std::to_string(text.size()) + ':';
        data_.insert(data_.end(), prefix.begin(), prefix.end());
        data_.insert(data_.end(), text.begin(), text.end());
    }

    void bytes(const Bytes& data)
    {
        const auto prefix = std::to_string(data.size()) + ':';
        data_.insert(data_.end(), prefix.begin(), prefix.end());
        data_.insert(data_.end(), data.begin(), data.end());
    }

    template <class Value>
    void number(Value value)
    {
        field(std::to_string(value));
    }

    void number(double value)
    {
        char text[64];
        const auto [end, error] = std::to_chars(text, text + sizeof text, value);
        if (error != std::errc{}) {
            throw BuildIntegrityError("A snapshot number cannot be serialized");
        }
        field(std::string_view(text, end));
    }

    Bytes finish() && { return std::move(data_); }

private:
    Bytes data_;
};

template <class Range>
void writeStrings(Writer& writer, const Range& values)
{
    writer.number(values.size());
    for (const auto& value : values) {
        writer.field(value);
    }
}

template <class Map>
void writeNumbers(Writer& writer, const Map& values)
{
    writer.number(values.size());
    for (const auto& [id, number] : values) {
        writer.field(id);
        writer.number(number);
    }
}

void writeAssetReferences(Writer& writer, const GameAsset::References& references)
{
    std::set<std::string> ids;
    for (const auto& reference : references) {
        ids.insert(reference->id());
    }
    writeStrings(writer, ids);
}

void writeObject(Writer& writer, const SceneObject& object)
{
    writer.field(object.id());
    writer.number(object.xMeters());
    writer.number(object.yMeters());
    writer.number(object.widthMeters());
    writer.number(object.heightMeters());
    writeAssetReferences(writer, object.ownAssets());
    writer.number(static_cast<bool>(object.prefab()));
    if (const auto& prefab = object.prefab()) {
        writer.field(prefab->id());
        writer.field(prefab->name());
        writer.number(prefab->defaultWidthMeters());
        writer.number(prefab->defaultHeightMeters());
        writeAssetReferences(writer, prefab->assets());
    }
}

void writeScene(Writer& writer, const Scene& scene)
{
    writer.field(scene.id());
    writer.field(scene.name());
    writer.number(scene.objectLimit());
    writer.number(scene.widthMeters());
    writer.number(scene.heightMeters());
    writer.number(scene.objects().size());
    for (const auto& entry : scene.objects()) {
        writeObject(writer, entry.second);
    }
}

void writeEnemy(Writer& writer, const EnemyArchetype& enemy, int count)
{
    writer.field(enemy.id());
    writer.field(enemy.name());
    writer.number(static_cast<int>(enemy.kind()));
    writer.number(enemy.health());
    writer.number(enemy.contactDamage());
    writer.number(enemy.scalingFactor());
    writer.number(count);
}

void writeEncounter(Writer& writer, const Encounter& encounter)
{
    writer.field(encounter.id());
    writer.number(encounter.timeLimitSeconds());
    writer.number(encounter.threatBudget());
    writer.number(encounter.mandatory());
    writer.number(encounter.singleWave());
    std::map<std::string_view, std::pair<const EnemyArchetype*, int>> groups;
    for (const auto& [enemy, count] : encounter.enemyCounts()) {
        groups.emplace(enemy->id(), std::pair{enemy.get(), count});
    }
    writer.number(groups.size());
    for (const auto& entry : groups) {
        writeEnemy(writer, *entry.second.first, entry.second.second);
    }
}

void writeSpawnPoint(Writer& writer, const SpawnPoint& point)
{
    writer.field(point.id());
    writer.number(point.xMeters());
    writer.number(point.yMeters());
    writer.number(static_cast<int>(point.enemyKind()));
    writer.number(point.maxAlive());
    writer.number(point.cooldownSeconds());
}

void writeZone(Writer& writer, const LevelZone& zone)
{
    zone.validateSpawnCapacity();
    writer.field(zone.id());
    writer.field(zone.name());
    writer.number(zone.widthMeters());
    writer.number(zone.heightMeters());
    writer.number(zone.spawnPoints().size());
    for (const auto& point : zone.spawnPoints()) {
        writeSpawnPoint(writer, point);
    }
    writer.number(zone.encounters().size());
    for (const auto& encounter : zone.encounters()) {
        writeEncounter(writer, *encounter);
    }
}

void writeLevel(Writer& writer, const GameLevel& level)
{
    writer.field(level.id());
    writer.field(level.name());
    writer.field(level.entryZoneId());
    writer.field(level.exitZoneId());
    writer.number(level.mandatory());
    writeScene(writer, level.scene());
    writer.number(level.zones().size());
    for (const auto& entry : level.zones()) {
        writeZone(writer, *entry.second);
    }
    writer.number(level.connections().size());
    for (const auto& edge : level.connections()) {
        writer.field(edge.source().id());
        writer.field(edge.destination().id());
        writer.number(edge.travelMinutes());
        writer.field(edge.requiredFlag().value_or(""));
    }
}

using ZoneLevels = std::map<const LevelZone*, std::string_view>;

void writeQuest(Writer& writer, const Quest& quest, const ZoneLevels& zoneLevels)
{
    writer.field(quest.id());
    writer.field(quest.title());
    writer.number(quest.requiredForCampaign());
    writer.number(quest.objectives().size());
    for (const auto& [id, objective] : quest.objectives()) {
        writer.field(id);
        writer.number(static_cast<int>(objective.eventType()));
        writer.field(zoneLevels.at(&objective.zone()));
        writer.field(objective.zone().id());
        writer.number(objective.requiredCount());
        writeStrings(writer, objective.prerequisiteIds());
    }
    const auto& reward = quest.reward();
    writer.field(reward.id());
    writeNumbers(writer, reward.weights());
    writeNumbers(writer, reward.quantities());
    writeStrings(writer, reward.guaranteedRewardIds());
}

Bytes serializeDesign(const GameDesign& design)
{
    Writer writer;
    writer.field(snapshotFormat);
    writer.field(design.projectId());
    writer.number(design.version());
    writer.field(design.startingLevelId().value_or(""));
    writeStrings(writer, design.levelOrder());
    writeStrings(writer, design.designFlags());
    ZoneLevels zoneLevels;
    writer.number(design.levels().size());
    for (const auto& [id, level] : design.levels()) {
        writeLevel(writer, level);
        for (const auto& entry : level.zones()) {
            zoneLevels.emplace(entry.second.get(), id);
        }
    }
    writer.number(design.quests().size());
    for (const auto& entry : design.quests()) {
        writeQuest(writer, entry.second, zoneLevels);
    }
    return std::move(writer).finish();
}

void requireCatalogAssets(const GameAsset::References& assets, const AssetCatalog& catalog)
{
    for (const auto& asset : assets) {
        if (catalog.findAsset(asset->id()).get() != asset.get()) {
            throw ProjectConflictError("A scene or prefab references a resource outside its project catalog");
        }
    }
}

void collectSceneRoots(const Scene& scene, const AssetCatalog& catalog, std::set<std::string>& roots)
{
    for (const auto& entry : scene.objects()) {
        const auto& object = entry.second;
        requireCatalogAssets(object.ownAssets(), catalog);
        if (const auto& prefab = object.prefab()) {
            requireCatalogAssets(prefab->assets(), catalog);
        }
    }
    auto ids = scene.collectSceneAssetIds();
    roots.merge(ids);
}

bool validMetric(double value) { return std::isfinite(value) && value >= 0.0; }

bool sameRevision(const AssetRevision& left, const AssetRevision& right)
{
    return left.version() == right.version() && left.contentHash() == right.contentHash() &&
           left.byteSize() == right.byteSize() && left.createdAt() == right.createdAt();
}

} // namespace

BuildManifest::BuildManifest(std::string projectId,
                             SourceRevision source,
                             BuildProfile profile,
                             int designVersion,
                             AssetRevision::Bytes designSnapshot,
                             AssetRevision::Selection assetVersions,
                             Metrics metrics)
    : projectId_(std::move(projectId)),
      source_(std::move(source)),
      profile_(std::move(profile)),
      designVersion_(designVersion),
      designHash_(AssetRevision::hashContent(designSnapshot)),
      designSnapshot_(std::move(designSnapshot)),
      assetVersions_(std::move(assetVersions)),
      metrics_(std::move(metrics))
{
    profile_.validateForTarget();
    if (!verifySnapshot()) {
        throw BuildIntegrityError("A build requires a valid source revision, design snapshot, resources and metrics");
    }
}

const std::string& BuildManifest::projectId() const noexcept { return projectId_; }

const SourceRevision& BuildManifest::source() const noexcept { return source_; }

const BuildProfile& BuildManifest::profile() const noexcept { return profile_; }

int BuildManifest::designVersion() const noexcept { return designVersion_; }

const std::string& BuildManifest::designHash() const noexcept { return designHash_; }

const AssetRevision::Bytes& BuildManifest::designSnapshot() const noexcept { return designSnapshot_; }

const AssetRevision::Selection& BuildManifest::assetVersions() const noexcept { return assetVersions_; }

const BuildManifest::Metrics& BuildManifest::metrics() const noexcept { return metrics_; }

BuildManifest BuildManifest::capture(const SourceRevision& source, const BuildProfile& profile,
                                    const GameDesign& design, const AssetCatalog& catalog)
{
    if (design.projectId() != catalog.projectId()) {
        throw ProjectConflictError("Build inputs must belong to the same project");
    }
    profile.validateForTarget();
    design.validatePlayableDesign();
    std::set<std::string> roots;
    std::set<const Scene*> scenes;
    double objects = 0.0;
    for (const auto& entry : design.levels()) {
        const auto& scene = entry.second.scene();
        if (scenes.insert(&scene).second) {
            collectSceneRoots(scene, catalog, roots);
            objects += static_cast<double>(scene.objects().size());
        }
    }
    auto revisions = catalog.resolveAssetVersions(roots);
    const auto usage = catalog.budget().checkCatalogBudget(catalog.assets(), revisions);
    Metrics metrics{{BuildMetric::AssetBytes, static_cast<double>(usage.totalBytes)},
                    {BuildMetric::TextureMemoryBytes, static_cast<double>(usage.textureMemoryBytes)},
                    {BuildMetric::AudioBytes, static_cast<double>(usage.audioBytes)},
                    {BuildMetric::LevelCount, static_cast<double>(design.levels().size())},
                    {BuildMetric::SceneObjectCount, objects}};
    return BuildManifest(design.projectId(), source, profile, design.version(), serializeDesign(design),
                         std::move(revisions), std::move(metrics));
}

bool BuildManifest::verifySnapshot() const
{
    if (projectId_.empty() || designVersion_ <= 0 || designSnapshot_.empty() ||
        !source_.verifySourceHash() || designHash_ != AssetRevision::hashContent(designSnapshot_)) {
        return false;
    }
    return std::ranges::all_of(assetVersions_, [](const auto& entry) {
        return entry.second && entry.first == entry.second->assetId() && entry.second->verifyContent();
    }) && std::ranges::all_of(metrics_, [](const auto& metric) { return validMetric(metric.second); });
}

std::string BuildManifest::calculateBuildKey() const
{
    return AssetRevision::hashContent(serializeMetadata());
}

BuildManifest::Difference BuildManifest::diffManifest(const BuildManifest& previous) const
{
    if (projectId_ != previous.projectId_) {
        throw ProjectConflictError("Only manifests from the same project can be compared");
    }
    Difference difference{source_.diffSourceFiles(previous.source_),
                          source_.commitId() != previous.source_.commitId() ||
                              source_.contentHash() != previous.source_.contentHash() ||
                              source_.committedAt() != previous.source_.committedAt(),
                          profile_.makeProfileFingerprint() != previous.profile_.makeProfileFingerprint(),
                          designVersion_ != previous.designVersion_ || designHash_ != previous.designHash_, {}, {}, {}, {}};
    for (const auto& [id, revision] : assetVersions_) {
        const auto before = previous.assetVersions_.find(id);
        if (before == previous.assetVersions_.end()) {
            difference.addedAssets.insert(id);
        } else if (!sameRevision(*revision, *before->second)) {
            difference.modifiedAssets.insert(id);
        }
    }
    for (const auto& before : previous.assetVersions_) {
        if (!assetVersions_.contains(before.first)) {
            difference.removedAssets.insert(before.first);
        }
    }
    for (const auto& [metric, value] : metrics_) {
        const auto before = previous.metrics_.find(metric);
        if (before == previous.metrics_.end() || before->second != value) {
            difference.changedMetrics.insert(metric);
        }
    }
    for (const auto& before : previous.metrics_) {
        if (!metrics_.contains(before.first)) {
            difference.changedMetrics.insert(before.first);
        }
    }
    return difference;
}

AssetRevision::Bytes BuildManifest::serializeMetadata() const
{
    Writer writer;
    writer.field(projectId_);
    writer.field(source_.commitId());
    writer.field(source_.contentHash());
    writer.number(source_.committedAt().time_since_epoch().count());
    writer.field(profile_.serializeParameters());
    writer.number(designVersion_);
    writer.field(designHash_);
    writer.number(assetVersions_.size());
    for (const auto& [id, revision] : assetVersions_) {
        writer.field(id);
        writer.number(revision->version());
        writer.field(revision->contentHash());
        writer.number(revision->byteSize());
        writer.number(revision->createdAt().time_since_epoch().count());
    }
    writer.number(metrics_.size());
    for (const auto& [metric, value] : metrics_) {
        writer.number(static_cast<int>(metric));
        writer.number(value == 0.0 ? 0.0 : value);
    }
    return std::move(writer).finish();
}

AssetRevision::Bytes BuildManifest::makePackage() const
{
    Writer body;
    body.bytes(serializeMetadata());
    body.number(source_.files().size());
    for (const auto& [path, hash] : source_.files()) {
        body.field(path);
        body.field(hash);
    }
    body.bytes(designSnapshot_);
    body.number(assetVersions_.size());
    for (const auto& [id, revision] : assetVersions_) {
        body.field(id);
        body.bytes(revision->content());
    }
    auto bytes = std::move(body).finish();
    Writer envelope;
    envelope.field(packageFormat);
    envelope.number(static_cast<int>(profile_.compression()));
    if (profile_.compression() == CompressionMode::RunLength) {
        const auto input = AssetRevision("package", 1, source_.committedAt(), std::move(bytes));
        envelope.bytes(input.repack(AssetRevision::Codec::RunLength, source_.committedAt()).content());
    } else {
        envelope.bytes(bytes);
    }
    return std::move(envelope).finish();
}

} // namespace gamedev
