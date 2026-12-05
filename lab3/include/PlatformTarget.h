#pragma once

#include <cstdint>
#include <set>
#include <string>

namespace gamedev {

class GameBuild;

enum class OptimizationMode { Debug, Release, Size };
enum class CompressionMode { None, RunLength };

// Задаёт архитектуру, допустимые настройки и предел размера сборки для установки.
class PlatformTarget {
public:
    // Описывает архитектуру платформы, поддерживаемые настройки и допустимый размер установки.
    PlatformTarget(std::string id,
                   std::string architecture,
                   std::set<std::string> supportedFeatures,
                   std::set<CompressionMode> allowedCompression,
                   std::set<OptimizationMode> supportedOptimizations,
                   std::uint64_t installationLimitBytes);

    // Возвращает идентификатор платформы.
    const std::string& id() const noexcept;
    // Возвращает архитектуру целевой платформы.
    const std::string& architecture() const noexcept;
    // Возвращает возможности, которые поддерживает платформа.
    const std::set<std::string>& supportedFeatures() const noexcept;
    // Возвращает разрешённые режимы сжатия.
    const std::set<CompressionMode>& allowedCompression() const noexcept;
    // Возвращает поддерживаемые режимы оптимизации.
    const std::set<OptimizationMode>& supportedOptimizations() const noexcept;
    // Возвращает предельный размер установки в байтах.
    std::uint64_t installationLimitBytes() const noexcept;
    // Сравнивает идентификаторы, архитектуру, возможности и ограничения двух платформ.
    bool operator==(const PlatformTarget& other) const;

    // Проверяет соответствие сборки платформе, допустимость настроек и размер установки.
    void checkInstallability(const GameBuild& build) const;
    // Возвращает только те из запрошенных возможностей, которые поддерживает платформа.
    std::set<std::string> suggestFeatures(const std::set<std::string>& requestedFeatures) const;

private:
    std::string id_;
    std::string architecture_;
    std::set<std::string> supportedFeatures_;
    std::set<CompressionMode> allowedCompression_;
    std::set<OptimizationMode> supportedOptimizations_;
    std::uint64_t installationLimitBytes_;
};

} // namespace gamedev
