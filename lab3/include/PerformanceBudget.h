#pragma once

#include "BuildManifest.h"

#include <cstdint>
#include <vector>

namespace gamedev {

class GameBuild;

// Сверяет частоту кадров, время загрузки, память и вызовы отрисовки с лимитами.
class PerformanceBudget {
public:
    struct Violation {
        BuildMetric metric;
        double measured;
        double limit;
    };

    struct Bottleneck {
        Violation violation;
        double relativeExcess;
    };

    // Задаёт для платформы нижнюю границу FPS и верхние пределы времени загрузки, памяти и вызовов отрисовки.
    PerformanceBudget(PlatformTarget target, double minFps, int maxLoadMs,
                      std::uint64_t maxMemoryBytes, int maxDrawCalls);

    // Возвращает целевую платформу.
    const PlatformTarget& target() const noexcept;
    // Возвращает минимальную допустимую частоту кадров.
    double minFps() const noexcept;
    // Возвращает максимальное допустимое время загрузки в миллисекундах.
    int maxLoadMs() const noexcept;
    // Возвращает предельное потребление памяти в байтах.
    std::uint64_t maxMemoryBytes() const noexcept;
    // Возвращает максимальное допустимое число вызовов отрисовки.
    int maxDrawCalls() const noexcept;

    // Сравнивает измерения сборки с ограничениями её платформы и возвращает найденные нарушения.
    std::vector<Violation> evaluatePerformance(const GameBuild& build, const BuildManifest::Metrics& metrics) const;
    // Сортирует нарушения бюджета по убыванию относительного отклонения от предела.
    std::vector<Bottleneck> rankBottlenecks(const GameBuild& build, const BuildManifest::Metrics& metrics) const;

private:
    PlatformTarget target_;
    double minFps_;
    int maxLoadMs_;
    std::uint64_t maxMemoryBytes_;
    int maxDrawCalls_;
};

} // namespace gamedev
