#pragma once

#include <memory>
#include <optional>
#include <set>
#include <string>

namespace gamedev {

class LevelZone;

// Задаёт направление перехода, время пути и условие доступа.
class ZoneConnection {
public:
    // Создаёт направленный переход между двумя зонами с длительностью и необязательным условием доступа.
    ZoneConnection(std::shared_ptr<const LevelZone> source,
                   std::shared_ptr<const LevelZone> destination,
                   double travelMinutes,
                   std::optional<std::string> requiredFlag = std::nullopt);

    // Возвращает зону, из которой начинается переход.
    const LevelZone& source() const noexcept;
    // Возвращает зону назначения перехода.
    const LevelZone& destination() const noexcept;
    // Возвращает время перехода в минутах.
    double travelMinutes() const noexcept;
    // Возвращает флаг, необходимый для перехода, если задано такое условие.
    const std::optional<std::string>& requiredFlag() const noexcept;

    // Проверяет, доступен ли переход при переданном наборе флагов.
    bool allowsTraversal(const std::set<std::string>& flags) const;
    // Проверяет доступность перехода и прибавляет время пути к минуте выхода.
    double arrivalMinute(double departureMinute, const std::set<std::string>& flags) const;

private:
    std::shared_ptr<const LevelZone> source_;
    std::shared_ptr<const LevelZone> destination_;
    double travelMinutes_;
    std::optional<std::string> requiredFlag_;
};

} // namespace gamedev
