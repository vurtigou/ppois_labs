#include "AssetCatalog.h"
#include "AudioAsset.h"
#include "GameDesign.h"
#include "GameStudio.h"
#include "LevelZone.h"
#include "Prefab.h"
#include "Scene.h"
#include "TextureAsset.h"
#include "exceptions.h"

#include "TestSupport.h"
#include <chrono>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>

using namespace gamedev;
using namespace std::chrono;

using lab3test::expectError;

namespace {

void addLevel(GameDesign& design, const std::string& id, const std::shared_ptr<Scene>& scene, bool mandatory)
{
    GameLevel level(id, id, scene, "zone", "zone", mandatory);
    level.registerZone(LevelZone("zone", "Zone", 10, 10));
    design.registerLevel(std::move(level));
}

} // namespace

void testAssets()
{
    const auto now = sys_seconds{sys_days{2026y / November / 29}};
    GameStudio studio("studio", "Studio");
    GameProject::Limits limits;
    limits.allowedAssetFormats = {"png", "wav", "raw"};
    limits.maxTotalAssetBytes = 250;
    limits.maxAudioBytes = 90;
    limits.maxTextureMemoryBytes = 80;
    limits.formatByteCaps = {{"png", 125}, {"wav", 95}};
    auto& project = studio.openProject("game", "Game", limits);
    auto& catalog = project.assetCatalog();
    auto& design = project.design();
    CHECK(catalog.projectId() == project.id() && design.projectId() == catalog.projectId());

    const auto audio = std::make_shared<AudioAsset>("sound", "Sound", "wav", 0.1, 48000, 2, 16);
    const auto texture = std::make_shared<TextureAsset>("texture", "Texture", "png", 5, 3, 4, 3);
    const auto model = std::make_shared<GameAsset>("model", "Model", "raw");
    const auto unused = std::make_shared<GameAsset>("unused", "Unused", "raw");
    CHECK(texture->estimateTextureMemory() == 72);
    const auto smaller = texture->fitTextureDimensions(4);
    CHECK(smaller.widthPixels == 4 && smaller.heightPixels == 2);
    CHECK(texture->fitTextureDimensions(20).heightPixels == 3);
    CHECK(audio->estimatePcmBytes() == 19200);
    CHECK(audio->durationSeconds() == 0.1 && audio->sampleRateHz() == 48000 && audio->channels() == 2 && audio->bitsPerSample() == 16);
    expectError<InvalidAssetRevisionError>([] { AudioAsset("bad", "Invalid audio", "wav", 1.0, 48000, 0, 16); });
    expectError<AssetBudgetExceededError>([] {
        AudioAsset("long", "Oversized audio", "wav", std::numeric_limits<double>::max(), 48000, 2, 16).estimatePcmBytes();
    });
    expectError<InvalidAssetRevisionError>([&] { texture->fitTextureDimensions(0); });
    CHECK(audio->fitAudioBitrate(600) == 48000);
    CHECK(audio->fitAudioBitrate(0) == 0);
    const AudioAsset subByteAudio("small", "Small", "wav", 2.1, 1, 1, 3);
    CHECK(subByteAudio.estimatePcmBytes() == 2);
    expectError<InvalidAssetRevisionError>([] { TextureAsset("bad", "Bad", "png", 2, 2, 4, 3); });
    const auto large = std::numeric_limits<int>::max();
    TextureAsset oversized("huge", "Huge", "png", large, large, large, 1);
    expectError<AssetBudgetExceededError>([&] { oversized.estimateTextureMemory(); });

    const AssetRevision badHash("texture", 1, "bad-hash", 3, now, {1, 2, 3});
    const AssetRevision badSize("texture", 1, AssetRevision::hashContent(AssetRevision::Bytes{1}), 2, now, {1});
    CHECK(!badHash.verifyContent() && !badSize.verifyContent());
    expectError<InvalidAssetRevisionError>([&] { badHash.repack(AssetRevision::Codec::RunLength, now); });
    expectError<InvalidAssetRevisionError>([&] { catalog.registerAsset(texture, badHash); });
    expectError<InvalidAssetRevisionError>([&] { catalog.registerAsset(texture, AssetRevision("sound", 1, now, {1})); });
    CHECK(!catalog.findAsset("texture") && texture->revisions().empty());
    const auto formatBad = std::make_shared<GameAsset>("badFormat", "Bad", "xyz");
    expectError<InvalidAssetRevisionError>([&] {
        catalog.registerAsset(formatBad, AssetRevision("badFormat", 1, now, {0}));
    });

    catalog.registerAsset(texture, AssetRevision("texture", 1, now, AssetRevision::Bytes(120, 1)));
    catalog.registerAsset(audio, AssetRevision("sound", 1, now, AssetRevision::Bytes(80, 2)));
    CHECK(texture->approvedVersion() == 1);
    CHECK(catalog.budget().maxTotalBytes() >= 200 && catalog.budget().maxTextureMemoryBytes() >= 72);
    CHECK(catalog.budget().maxAudioBytes() >= 80 && catalog.budget().formatByteCaps().contains("png"));
    expectError<InvalidAssetRevisionError>([&] {
        catalog.budget().checkCatalogBudget(catalog.assets(), {{"foreign", texture->approvedRevision()}});
    });
    expectError<AssetBudgetExceededError>([] { AssetBudget(100, 100, 100, {{"", 10}}); });
    const auto pairUsage = catalog.budget().checkCatalogBudget(catalog.assets(), catalog.approvedRevisions());
    CHECK(pairUsage.totalBytes == 200 && pairUsage.textureMemoryBytes == 72 && pairUsage.audioBytes == 80);
    CHECK(pairUsage.bytesByFormat.at("png") == 120);
    catalog.registerAsset(model, AssetRevision("model", 1, now, AssetRevision::Bytes(20, 3)));
    catalog.registerAsset(unused, AssetRevision("unused", 1, now, AssetRevision::Bytes(10, 4)));

    const auto duplicate = std::make_shared<GameAsset>("unused", "Duplicate", "raw");
    expectError<ProjectConflictError>([&] { catalog.registerAsset(duplicate, AssetRevision("unused", 1, now, {0})); });
    const auto tooLarge = std::make_shared<GameAsset>("tooLarge", "Too large", "raw");
    expectError<AssetBudgetExceededError>([&] {
        catalog.registerAsset(tooLarge, AssetRevision("tooLarge", 1, now, AssetRevision::Bytes(21, 0)));
    });
    CHECK(!catalog.findAsset("tooLarge") && tooLarge->revisions().empty());
    const auto memoryFull = std::make_shared<TextureAsset>("newTex", "New texture", "png", 2, 2, 4, 1);
    expectError<AssetBudgetExceededError>([&] {
        catalog.registerAsset(memoryFull, AssetRevision("newTex", 1, now, {0}));
    });
    CHECK(!memoryFull->approvedVersion());

    catalog.linkAssets(*model, *texture, 1);
    catalog.linkAssets(*model, *audio, 1);
    catalog.linkAssets(*texture, *audio, 1);
    catalog.linkAssets(*texture, *audio, 2);
    catalog.linkAssets(*texture, *audio, 1);
    CHECK(catalog.dependencies().size() == 3 && catalog.dependencies().back().minimumVersion() == 2);
    CHECK(!catalog.dependencies().back().acceptsRevision(*audio->approvedRevision()));
    expectError<ProjectConflictError>([&] {
        catalog.dependencies().back().mergeVersionRequirements(catalog.dependencies().front());
    });
    expectError<DependencyCycleError>([&] { catalog.linkAssets(*audio, *model, 1); });
    expectError<DependencyCycleError>([&] { catalog.linkAssets(*audio, *audio, 1); });
    expectError<InvalidAssetRevisionError>([&] { catalog.resolveAssetVersions({"model"}); });
    expectError<InvalidAssetRevisionError>([&] { catalog.resolveAssetVersions({"unknown"}); });
    const auto snapshot = catalog.resolveAssetVersions({"sound"});
    CHECK(snapshot.at("sound")->version() == 1);

    const auto encodedLong = AssetRevision("unused", 8, now, AssetRevision::Bytes(300, 7))
        .repack(AssetRevision::Codec::RunLength, now + seconds{1});
    CHECK((encodedLong.content() == AssetRevision::Bytes{255, 7, 45, 7}));
    CHECK(encodedLong.version() == 9 && encodedLong.verifyContent());
    auto encodedAudio = audio->approvedRevision()->repack(AssetRevision::Codec::RunLength, now + seconds{1});
    CHECK((encodedAudio.content() == AssetRevision::Bytes{80, 2}));
    audio->registerRevision(std::move(encodedAudio));
    CHECK(audio->compareRevisions(1, 2).byteDelta == -78);
    CHECK(audio->compareRevisions(2, 1).byteDelta == 78);
    CHECK(audio->compareRevisions(1, 2).contentChanged);
    auto& foreign = studio.openProject("foreign", "Foreign", limits);
    expectError<ProjectConflictError>([&] { audio->approveRevision(2, foreign.assetCatalog()); });
    CHECK(audio->approvedVersion() == 1);
    audio->approveRevision(2, catalog);
    CHECK(snapshot.at("sound")->version() == 1 && snapshot.at("sound")->byteSize() == 80);

    const auto resolved = catalog.resolveAssetVersions({"model", "sound"});
    CHECK(resolved.size() == 3 && resolved.at("sound")->version() == 2 && resolved.at("sound")->byteSize() == 2);
    CHECK(catalog.dependencies().back().acceptsRevision(*resolved.at("sound")));
    audio->registerRevision(AssetRevision("sound", 3, now, AssetRevision::Bytes(91, 2)));
    expectError<AssetBudgetExceededError>([&] { audio->approveRevision(3, catalog); });
    CHECK(audio->approvedVersion() == 2);
    expectError<InvalidAssetRevisionError>([&] { audio->approveRevision(1, catalog); });

    const auto raw = texture->approvedRevision()->repack(AssetRevision::Codec::Raw, now);
    texture->registerRevision(raw);
    CHECK(!texture->compareRevisions(1, 2).contentChanged && texture->compareRevisions(1, 2).byteDelta == 0);
    texture->registerRevision(AssetRevision("texture", 3, now, AssetRevision::Bytes(126, 1)));
    expectError<AssetBudgetExceededError>([&] { texture->approveRevision(3, catalog); });
    CHECK(texture->approvedVersion() == 1);
    texture->approveRevision(2, catalog);
    CHECK(resolved.at("texture")->version() == 1);

    const auto savings = catalog.budget().recommendSpaceSavings(catalog.assets(), catalog.approvedRevisions(), 125);
    CHECK((savings.assetIds == std::vector<std::string>{"texture", "model"}));
    CHECK(savings.sufficient && savings.coveredBytes == 140);
    const auto insufficient = catalog.budget().recommendSpaceSavings(catalog.assets(), catalog.approvedRevisions(), 999);
    CHECK(!insufficient.sufficient && insufficient.coveredBytes == 152);
    CHECK(catalog.budget().recommendSpaceSavings(catalog.assets(), catalog.approvedRevisions(), 0).assetIds.empty());

    auto parentScene = std::make_shared<Scene>("parent", "Parent scene", 2, 10, 10);
    const auto prefab = std::make_shared<Prefab>("prefab", "Prefab", 2, 1, GameAsset::References{model});
    const auto draft = prefab->instantiate("sprite", 1, 1, 2);
    CHECK(draft.widthMeters() == 4 && draft.heightMeters() == 2 && draft.prefab().get() == prefab.get());
    expectError<ScenePlacementError>([&] { prefab->instantiate("invalid", 0, 0, 0); });
    CHECK(prefab->estimatePrefabBytes(resolved) == 20);
    expectError<InvalidAssetRevisionError>([&] { prefab->estimatePrefabBytes({}); });
    const auto bothPrefab = std::make_shared<Prefab>("both", "Both", 1, 1, GameAsset::References{model, texture});
    CHECK(bothPrefab->estimatePrefabBytes(resolved) == 140);

    auto& sprite = parentScene->placeObject(draft);
    expectError<ScenePlacementError>([&] { parentScene->placeObject(draft); });
    expectError<ScenePlacementError>([&] { parentScene->placeObject(SceneObject("overlap", 4, 1, 2, 2)); });
    expectError<ScenePlacementError>([&] { parentScene->placeObject(SceneObject("outside", 9, 1, 2, 2)); });
    auto& neighbor = parentScene->placeObject(SceneObject("neighbor", 5, 1, 2, 2, nullptr, {unused, model}));
    CHECK(!sprite.collidesWith(neighbor));
    expectError<ScenePlacementError>([&] { neighbor.moveWithinScene(*parentScene, 4, 1); });
    CHECK(neighbor.xMeters() == 5 && neighbor.yMeters() == 1);
    neighbor.moveWithinScene(*parentScene, 8, 8);
    CHECK(neighbor.xMeters() == 8 && neighbor.yMeters() == 8);
    expectError<ScenePlacementError>([&] { parentScene->placeObject(SceneObject("overLimit", 0, 0, 1, 1)); });
    CHECK((parentScene->collectSceneAssetIds() == std::set<std::string>{"model", "unused"}));

    auto directScene = std::make_shared<Scene>("direct", "Direct scene", 2, 10, 10);
    directScene->placeObject(SceneObject("audioObject", 0, 0, 1, 1, nullptr, {audio}));
    expectError<ScenePlacementError>([&] { sprite.moveWithinScene(*directScene, 1, 1); });
    SceneObject detached("sprite", 0, 0, 1, 1);
    expectError<ScenePlacementError>([&] { detached.moveWithinScene(*parentScene, 1, 1); });
    addLevel(design, "level1", parentScene, true);
    addLevel(design, "level2", directScene, true);
    addLevel(design, "level3", parentScene, false);
    addLevel(design, "level4", std::make_shared<Scene>("neutral", "Neutral", 0, 1, 1), false);
    design.setStartingLevel("level1");
    design.setLevelOrder({"level1", "level2"});
    design.validatePlayableDesign();
    CHECK(&design.levels().at("level1").scene() == parentScene.get());
    const auto sceneSelection = catalog.resolveAssetVersions(design.levels().at("level1").scene().collectSceneAssetIds());
    CHECK(sceneSelection.size() == 4);

    const auto removal = catalog.planAssetRemoval("sound", design);
    CHECK((removal.dependentAssetIds == std::set<std::string>{"model", "texture"}));
    CHECK((removal.affectedSceneIds == std::set<std::string>{"direct", "parent"}));
    CHECK((removal.affectedLevelIds == std::set<std::string>{"level1", "level2", "level3"}));
    CHECK(catalog.findAsset("sound") == audio);
    expectError<ProjectConflictError>([&] { catalog.planAssetRemoval("sound", foreign.design()); });
    std::cout << "Asset catalog, scenes and real game design integration passed\n";
}
