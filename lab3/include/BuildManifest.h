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

// Фиксирует входные данные сборки, по которым можно вычислить её ключ и собрать пакет.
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

    // Сохраняет исходники, профиль, снимок дизайна, версии ресурсов и метрики одной сборки.
    BuildManifest(std::string projectId,
                  SourceRevision source,
                  BuildProfile profile,
                  int designVersion,
                  AssetRevision::Bytes designSnapshot,
                  AssetRevision::Selection assetVersions,
                  Metrics metrics);

    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает снимок исходников, использованный для сборки.
    const SourceRevision& source() const noexcept;
    // Возвращает настройки сборки.
    const BuildProfile& profile() const noexcept;
    // Возвращает номер версии дизайна игры.
    int designVersion() const noexcept;
    // Возвращает сохранённый хеш снимка дизайна.
    const std::string& designHash() const noexcept;
    // Возвращает байты снимка дизайна игры.
    const AssetRevision::Bytes& designSnapshot() const noexcept;
    // Возвращает выбранные для сборки версии ресурсов.
    const AssetRevision::Selection& assetVersions() const noexcept;
    // Возвращает значения метрик, сохранённые в манифесте.
    const Metrics& metrics() const noexcept;

    // Фиксирует исходники, профиль, дизайн, используемые ресурсы и метрики проекта в одном манифесте.
    static BuildManifest capture(const SourceRevision& source, const BuildProfile& profile,
                                 const GameDesign& design, const AssetCatalog& catalog);
    // Вычисляет ключ сборки по метаданным манифеста.
    std::string calculateBuildKey() const;
    // Находит различия в исходниках, профиле, дизайне, ресурсах и метриках двух манифестов проекта.
    Difference diffManifest(const BuildManifest& previous) const;
    // Собирает один пакет из метаданных, списка исходников с хешами, дизайна и байтов ресурсов.
    AssetRevision::Bytes makePackage() const;
    // Проверяет целостность исходников, снимка дизайна и выбранных версий ресурсов, а также допустимость метрик.
    bool verifySnapshot() const;

private:
    // Записывает метаданные манифеста в байты в фиксированном порядке.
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
