#pragma once

#include "SceneObject.h"

#include <cstdint>
#include <memory>
#include <string>

namespace gamedev {

// Хранит заготовку объекта, из которой можно создать экземпляры с разными размерами и координатами.
class Prefab : public std::enable_shared_from_this<Prefab> {
public:
    // Создаёт шаблон игрового объекта с базовыми размерами и ссылками на ресурсы.
    Prefab(std::string id, std::string name, double defaultWidthMeters, double defaultHeightMeters, GameAsset::References assets);
    // Запрещает создание копии шаблона.
    Prefab(const Prefab&) = delete;
    // Запрещает копирующее присваивание для шаблона.
    Prefab& operator=(const Prefab&) = delete;

    // Возвращает идентификатор шаблона.
    const std::string& id() const noexcept;
    // Возвращает название шаблона.
    const std::string& name() const noexcept;
    // Возвращает базовую ширину объекта шаблона в метрах.
    double defaultWidthMeters() const noexcept;
    // Возвращает базовую высоту объекта шаблона в метрах.
    double defaultHeightMeters() const noexcept;
    // Возвращает ресурсы, которые использует шаблон.
    const GameAsset::References& assets() const noexcept;

    // Создаёт по шаблону объект с заданными координатами и масштабом.
    SceneObject instantiate(std::string objectId, double x, double y, double scale) const;
    // Суммирует размеры выбранных версий ресурсов шаблона, учитывая каждый ресурс один раз.
    std::uint64_t estimatePrefabBytes(const AssetRevision::Selection& revisionByAsset) const;

private:
    std::string id_;
    std::string name_;
    double defaultWidthMeters_;
    double defaultHeightMeters_;
    GameAsset::References assets_;
};

} // namespace gamedev
