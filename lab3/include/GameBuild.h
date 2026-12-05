#pragma once

#include "BuildArtifact.h"
#include "BuildManifest.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

// Объединяет номер готовой сборки, её манифест и выходные файлы.
class GameBuild {
public:
    struct FileSize {
        std::uint64_t previousBytes;
        std::uint64_t currentBytes;
    };

    struct SizeDifference {
        std::map<std::string, FileSize> corresponding;
        std::map<std::string, std::uint64_t> added;
        std::map<std::string, std::uint64_t> removed;
    };

    // Объединяет номер и время сборки с её манифестом и готовыми артефактами.
    GameBuild(std::string id, std::string projectId, int buildNumber, BuildManifest manifest,
              std::shared_ptr<const BuildArtifact::Bundle> artifacts, std::chrono::sys_seconds builtAt);

    // Возвращает идентификатор сборки.
    const std::string& id() const noexcept;
    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает порядковый номер сборки.
    int buildNumber() const noexcept;
    // Возвращает манифест с входными данными сборки.
    const BuildManifest& manifest() const noexcept;
    // Возвращает набор файлов, входящих в сборку.
    const BuildArtifact::Bundle& artifacts() const noexcept;
    // Возвращает время создания сборки.
    std::chrono::sys_seconds builtAt() const noexcept;

    // Проверяет целостность снимка манифеста и соответствие ему всех файлов сборки.
    bool verifyBuildIntegrity() const;
    // Сопоставляет размеры одноимённых файлов двух сборок проекта и перечисляет добавленные и удалённые файлы.
    SizeDifference compareBuildSize(const GameBuild& previous) const;

private:
    std::string id_;
    std::string projectId_;
    int buildNumber_;
    BuildManifest manifest_;
    std::shared_ptr<const BuildArtifact::Bundle> artifacts_;
    std::chrono::sys_seconds builtAt_;
};

} // namespace gamedev
