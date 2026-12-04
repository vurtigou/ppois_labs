#pragma once

#include "AssetRevision.h"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

class AssetCatalog;

// Хранит формат и историю версий игрового ресурса и позволяет утвердить нужную версию.
class GameAsset {
public:
    using CatalogEntries = std::map<std::string, std::shared_ptr<GameAsset>>;
    using References = std::set<std::shared_ptr<const GameAsset>, std::owner_less<>>;

    struct RevisionDifference {
        bool contentChanged;
        std::int64_t byteDelta;
    };

    // Создаёт игровой ресурс с идентификатором, названием и форматом.
    GameAsset(std::string id, std::string name, std::string format);
    // Обеспечивает корректное уничтожение текстур и аудиоресурсов через указатель на базовый ресурс.
    virtual ~GameAsset();
    // Запрещает создание копии ресурса.
    GameAsset(const GameAsset&) = delete;
    // Запрещает копирующее присваивание для ресурса.
    GameAsset& operator=(const GameAsset&) = delete;

    // Возвращает идентификатор ресурса.
    const std::string& id() const noexcept;
    // Возвращает название ресурса.
    const std::string& name() const noexcept;
    // Возвращает формат ресурса.
    const std::string& format() const noexcept;
    // Возвращает историю зарегистрированных версий ресурса.
    const std::vector<std::shared_ptr<const AssetRevision>>& revisions() const noexcept;
    // Возвращает номер утверждённой версии, если она выбрана.
    std::optional<int> approvedVersion() const noexcept;
    // Возвращает указатель на утверждённую версию ресурса, если она есть.
    std::shared_ptr<const AssetRevision> approvedRevision() const noexcept;

    // Проверяет новую версию ресурса и добавляет её в историю версий.
    void registerRevision(AssetRevision revision);
    // Проверяет целостность версии и бюджет каталога, затем назначает эту версию утверждённой.
    void approveRevision(int version, const AssetCatalog& catalog);
    // Сравнивает хеши двух версий ресурса и вычисляет изменение размера в байтах.
    RevisionDifference compareRevisions(int fromVersion, int toVersion) const;

private:
    friend class AssetCatalog;

    // Ищет версию ресурса по номеру и возвращает пустой указатель, если такой версии нет.
    std::shared_ptr<const AssetRevision> findRevision(int version) const noexcept;
    // Проверяет принадлежность версии ресурсу, уникальность номера и целостность данных.
    void validateNewRevision(const AssetRevision& revision) const;

    std::string id_;
    std::string name_;
    std::string format_;
    std::vector<std::shared_ptr<const AssetRevision>> revisions_;
    std::optional<int> approvedVersion_;
};

} // namespace gamedev
