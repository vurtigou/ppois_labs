#pragma once

#include <memory>

namespace gamedev {

class AssetRevision;
class GameAsset;

// Указывает, какой другой ресурс нужен и какая его версия подходит.
class AssetDependency {
public:
    // Связывает ресурс с требуемым ресурсом и задаёт минимальную подходящую версию.
    AssetDependency(std::shared_ptr<const GameAsset> owner,
                    std::shared_ptr<const GameAsset> required,
                    int minimumVersion);

    // Возвращает ресурс, которому нужна зависимость.
    const GameAsset& owner() const noexcept;
    // Возвращает ресурс, от которого зависит владелец.
    const GameAsset& required() const noexcept;
    // Возвращает минимальный допустимый номер версии требуемого ресурса.
    int minimumVersion() const noexcept;

    // Проверяет, принадлежит ли версия нужному ресурсу и достигает ли она минимального номера.
    bool acceptsRevision(const AssetRevision& revision) const noexcept;
    // Для одной пары ресурсов выбирает более строгий минимум версии.
    AssetDependency mergeVersionRequirements(const AssetDependency& other) const;

private:
    std::shared_ptr<const GameAsset> owner_;
    std::shared_ptr<const GameAsset> required_;
    int minimumVersion_;
};

} // namespace gamedev
