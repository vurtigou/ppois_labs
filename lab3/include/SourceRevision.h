#pragma once

#include <chrono>
#include <map>
#include <set>
#include <string>

namespace gamedev {

// Хранит идентификатор коммита и хеши файлов и позволяет сравнить два снимка исходников.
class SourceRevision {
public:
    using Files = std::map<std::string, std::string>;

    struct FileDiff {
        std::set<std::string> added;
        std::set<std::string> removed;
        std::set<std::string> modified;
    };

    // Создаёт снимок исходников и вычисляет общий хеш по путям файлов и их хешам.
    SourceRevision(std::string commitId, Files files, std::chrono::sys_seconds committedAt);
    // Создаёт снимок исходников с переданным хешем, который можно сверить с таблицей файлов.
    SourceRevision(std::string commitId, std::string contentHash, Files files, std::chrono::sys_seconds committedAt);

    // Возвращает идентификатор коммита со снимком исходников.
    const std::string& commitId() const noexcept;
    // Возвращает сохранённый хеш содержимого.
    const std::string& contentHash() const noexcept;
    // Возвращает таблицу путей исходных файлов и их хешей.
    const Files& files() const noexcept;
    // Возвращает время фиксации версии исходников.
    std::chrono::sys_seconds committedAt() const noexcept;

    // Находит добавленные, удалённые и изменённые файлы относительно базовой версии исходников.
    FileDiff diffSourceFiles(const SourceRevision& baseRevision) const;
    // Пересчитывает хеш по таблице файлов и сверяет его с сохранённым хешем снимка.
    bool verifySourceHash() const;

private:
    // Приводит пути к единому виду и проверяет корректность записей о файлах.
    static Files normalizeFiles(const Files& files);
    // Вычисляет общий хеш снимка по упорядоченным путям и хешам файлов.
    static std::string calculateHash(const Files& files);

    std::string commitId_;
    std::string contentHash_;
    Files files_;
    std::chrono::sys_seconds committedAt_;
};

} // namespace gamedev
