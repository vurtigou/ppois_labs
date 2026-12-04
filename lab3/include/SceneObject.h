#pragma once

#include "GameAsset.h"

#include <memory>
#include <string>

namespace gamedev {

class Prefab;
class Scene;

// Описывает отдельный объект сцены с координатами, размерами и ссылками на ресурсы.
class SceneObject {
public:
    // Создаёт объект сцены с заданными координатами, размерами и ссылками на шаблон и ресурсы.
    SceneObject(std::string id,
                double xMeters,
                double yMeters,
                double widthMeters,
                double heightMeters,
                std::shared_ptr<const Prefab> prefab = nullptr,
                GameAsset::References ownAssets = {});
    // Копирует положение, размеры и ссылки объекта на шаблон и ресурсы.
    SceneObject(const SceneObject& other);
    // Запрещает копирующее присваивание для объекта сцены.
    SceneObject& operator=(const SceneObject&) = delete;

    // Возвращает идентификатор объекта сцены.
    const std::string& id() const noexcept;
    // Возвращает координату по горизонтали в метрах.
    double xMeters() const noexcept;
    // Возвращает координату по вертикали в метрах.
    double yMeters() const noexcept;
    // Возвращает ширину в метрах.
    double widthMeters() const noexcept;
    // Возвращает высоту в метрах.
    double heightMeters() const noexcept;
    // Возвращает указатель на шаблон объекта, если он задан.
    const std::shared_ptr<const Prefab>& prefab() const noexcept;
    // Возвращает ресурсы, непосредственно связанные с объектом сцены.
    const GameAsset::References& ownAssets() const noexcept;

    // Проверяет, перекрываются ли площади двух объектов в их текущих координатах.
    bool collidesWith(const SceneObject& other) const noexcept;
    // Проверяет принадлежность сцене и допустимость позиции, затем перемещает объект.
    void moveWithinScene(Scene& scene, double x, double y);

private:
    friend class Scene;

    // Проверяет пересечение с другим объектом при предполагаемых координатах текущего объекта.
    bool overlapsAt(const SceneObject& other, double x, double y) const noexcept;

    std::string id_;
    double xMeters_;
    double yMeters_;
    double widthMeters_;
    double heightMeters_;
    std::shared_ptr<const Prefab> prefab_;
    GameAsset::References ownAssets_;
};

} // namespace gamedev
