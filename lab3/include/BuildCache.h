#pragma once

#include "BuildArtifact.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace gamedev {

class BuildManifest;

// Хранит готовые файлы по ключу сборки, чтобы повторно использовать их при тех же входных данных.
class BuildCache {
public:
    using Bundle = std::shared_ptr<const BuildArtifact::Bundle>;

    // Создаёт пустой кэш артефактов с заданным пределом размера в байтах.
    explicit BuildCache(std::uint64_t maxBytes);

    // Возвращает предельный размер кэша в байтах.
    std::uint64_t maxBytes() const noexcept;
    // Возвращает число наборов артефактов в кэше.
    std::size_t entryCount() const noexcept;
    // Ищет по ключу манифеста целый набор файлов, обновляет время его использования и удаляет повреждённую запись.
    Bundle reuseArtifacts(const BuildManifest& manifest, std::chrono::sys_seconds now);
    // Сохраняет проверенный набор файлов, если он помещается в кэш, освобождая место при необходимости.
    void cacheArtifacts(const BuildManifest& manifest, Bundle artifacts, std::chrono::sys_seconds now);

private:
    using Entries = std::map<std::string, Bundle>;
    using AccessTimes = std::map<std::string, std::chrono::sys_seconds>;

    // Суммирует размер всех наборов файлов в переданных записях кэша.
    static std::uint64_t usedBytes(const Entries& entries);
    // Удаляет дольше всего не использовавшиеся записи, пока оставшиеся не уложатся в заданный размер.
    static void evictUntilFits(Entries& entries, AccessTimes& times, std::uint64_t availableBytes);

    std::uint64_t maxBytes_;
    Entries artifactsByKey_;
    AccessTimes lastUsedAtByKey_;
};

} // namespace gamedev
