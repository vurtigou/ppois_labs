#pragma once

#include "AssetBudget.h"
#include "AssetDependency.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class GameDesign;

// Регистрирует ресурсы и подбирает утверждённые версии с учётом зависимостей и бюджета.
class AssetCatalog {
public:
    struct RemovalPlan {
        std::set<std::string> dependentAssetIds;
        std::set<std::string> affectedSceneIds;
        std::set<std::string> affectedLevelIds;
    };

    // Создаёт каталог ресурсов проекта с заданным бюджетом и списком разрешённых форматов.
    AssetCatalog(std::string projectId, std::set<std::string> allowedFormats, AssetBudget budget);
    // Запрещает создание копии каталога ресурсов.
    AssetCatalog(const AssetCatalog&) = delete;
    // Запрещает копирующее присваивание для каталога ресурсов.
    AssetCatalog& operator=(const AssetCatalog&) = delete;

    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает зарегистрированные ресурсы по их идентификаторам.
    const GameAsset::CatalogEntries& assets() const noexcept;
    // Возвращает связи между ресурсами каталога.
    const std::vector<AssetDependency>& dependencies() const noexcept;
    // Возвращает разрешённые форматы ресурсов.
    const std::set<std::string>& allowedFormats() const noexcept;
    // Возвращает ограничения каталога на размер ресурсов.
    const AssetBudget& budget() const noexcept;
    // Ищет ресурс по идентификатору и возвращает пустой указатель, если ресурс отсутствует.
    std::shared_ptr<GameAsset> findAsset(const std::string& id) const noexcept;
    // Собирает утверждённые версии ресурсов по их идентификаторам.
    AssetRevision::Selection approvedRevisions() const;

    // Проверяет формат, первую версию и бюджет, затем регистрирует ресурс и утверждает эту версию.
    void registerAsset(const std::shared_ptr<GameAsset>& asset, AssetRevision revision);
    // Добавляет зависимость без цикла или уточняет минимальную версию для существующей связи.
    void linkAssets(const GameAsset& owner, const GameAsset& dependency, int minimumVersion);
    // Подбирает утверждённые версии ресурсов и всех их зависимостей с учётом минимально допустимых версий.
    AssetRevision::Selection resolveAssetVersions(const std::set<std::string>& rootAssetIds) const;
    // Находит зависимые ресурсы, сцены и уровни, которые затронет удаление выбранного ресурса.
    RemovalPlan planAssetRemoval(const std::string& assetId, const GameDesign& design) const;

private:
    friend class GameAsset;

    using Outgoing = std::map<std::string, std::vector<const AssetDependency*>>;

    // Проверяет, что каталог содержит именно переданный объект ресурса, и возвращает указатель на него.
    const std::shared_ptr<GameAsset>& requireRegistered(const GameAsset& asset) const;
    // Проверяет принадлежность ресурса каталогу и соблюдение бюджета при замене его утверждённой версии.
    void validateApproval(const GameAsset& asset, const std::shared_ptr<const AssetRevision>& revision) const;
    // Группирует исходящие зависимости по ресурсам, которым они нужны.
    Outgoing outgoingDependencies() const;
    // Проверяет, ведёт ли цепочка зависимостей от одного ресурса к другому.
    bool reachesAsset(const std::string& origin, const std::string& target) const;
    // Собирает ресурсы, которые прямо или косвенно зависят от указанного ресурса.
    std::set<std::string> collectDependents(const std::string& assetId) const;

    std::string projectId_;
    GameAsset::CatalogEntries assets_;
    std::vector<AssetDependency> dependencies_;
    std::set<std::string> allowedFormats_;
    AssetBudget budget_;
};

} // namespace gamedev
