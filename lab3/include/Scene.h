#pragma once

#include "SceneObject.h"

#include <cstddef>
#include <map>
#include <set>
#include <string>

namespace gamedev {

// Хранит расставленные объекты, проверяет их размещение и собирает нужные сцене ресурсы.
class Scene {
public:
    // Создаёт сцену с заданными размерами и ограничением на число объектов.
    Scene(std::string id, std::string name, std::size_t objectLimit, double widthMeters, double heightMeters);
    // Запрещает создание копии сцены.
    Scene(const Scene&) = delete;
    // Запрещает копирующее присваивание для сцены.
    Scene& operator=(const Scene&) = delete;

    // Возвращает идентификатор сцены.
    const std::string& id() const noexcept;
    // Возвращает название сцены.
    const std::string& name() const noexcept;
    // Возвращает размещённые объекты сцены по их идентификаторам.
    const std::map<std::string, SceneObject>& objects() const noexcept;
    // Возвращает максимальное число объектов на сцене.
    std::size_t objectLimit() const noexcept;
    // Возвращает ширину в метрах.
    double widthMeters() const noexcept;
    // Возвращает высоту в метрах.
    double heightMeters() const noexcept;

    // Проверяет размещение, сохраняет копию объекта на сцене и возвращает ссылку на неё.
    SceneObject& placeObject(const SceneObject& sceneObject);
    // Собирает уникальные идентификаторы ресурсов, используемых объектами сцены и их шаблонами.
    std::set<std::string> collectSceneAssetIds() const;

private:
    friend class SceneObject;

    // Проверяет границы сцены и отсутствие пересечений с другими объектами в предполагаемой позиции.
    void validatePlacement(const SceneObject& object, double x, double y) const;

    std::string id_;
    std::string name_;
    std::map<std::string, SceneObject> objects_;
    std::size_t objectLimit_;
    double widthMeters_;
    double heightMeters_;
};

} // namespace gamedev
