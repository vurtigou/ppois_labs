#pragma once

#include "PlatformTarget.h"

#include <set>
#include <string>

namespace gamedev {

// Хранит выбранные для платформы настройки оптимизации, сжатия и функций игры.
class BuildProfile {
public:
    // Объединяет платформу, режимы оптимизации и сжатия и выбранные возможности игры в профиль сборки.
    BuildProfile(std::string id,
                 PlatformTarget target,
                 OptimizationMode optimization,
                 std::set<std::string> featureFlags,
                 CompressionMode compression);

    // Возвращает идентификатор профиля сборки.
    const std::string& id() const noexcept;
    // Возвращает целевую платформу.
    const PlatformTarget& target() const noexcept;
    // Возвращает выбранный режим оптимизации.
    OptimizationMode optimization() const noexcept;
    // Возвращает включённые возможности сборки.
    const std::set<std::string>& featureFlags() const noexcept;
    // Возвращает выбранный режим сжатия.
    CompressionMode compression() const noexcept;

    // Проверяет поддержку выбранных возможностей, оптимизации и сжатия целевой платформой.
    void validateForTarget() const;
    // Вычисляет хеш настроек профиля и параметров целевой платформы.
    std::string makeProfileFingerprint() const;

private:
    friend class BuildManifest;

    // Записывает настройки профиля и платформы в строку с фиксированным порядком полей.
    std::string serializeParameters() const;

    std::string id_;
    PlatformTarget target_;
    OptimizationMode optimization_;
    std::set<std::string> featureFlags_;
    CompressionMode compression_;
};

} // namespace gamedev
