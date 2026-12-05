#pragma once

#include "AssetRevision.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gamedev {

// Хранит один выходной файл сборки и позволяет проверить его по контрольной сумме.
class BuildArtifact {
public:
    using Bytes = AssetRevision::Bytes;
    using Bundle = std::vector<BuildArtifact>;

    // Создаёт файл сборки и вычисляет его размер и контрольную сумму по переданным байтам.
    BuildArtifact(std::string name, Bytes blob, std::string manifestKey);
    // Создаёт файл сборки с переданными размером и контрольной суммой для последующей проверки.
    BuildArtifact(std::string name, Bytes blob, std::string checksum, std::string manifestKey, std::uint64_t byteSize);

    // Возвращает название файла сборки.
    const std::string& name() const noexcept;
    // Возвращает байты файла сборки.
    const Bytes& blob() const noexcept;
    // Возвращает сохранённую контрольную сумму файла.
    const std::string& checksum() const noexcept;
    // Возвращает ключ манифеста, к которому относится файл.
    const std::string& manifestKey() const noexcept;
    // Возвращает сохранённый размер в байтах.
    std::uint64_t byteSize() const noexcept;

    // Проверяет имя файла, ключ манифеста, размер данных и контрольную сумму.
    bool verifyArtifact() const;
    // Делит проверенный файл на пронумерованные части, каждая из которых укладывается в заданный размер.
    Bundle splitArtifact(std::size_t maxPartBytes) const;

    // Проверяет, что набор непуст, имена файлов уникальны и все файлы целы и относятся к указанному манифесту.
    static bool verifyBundle(const Bundle& artifacts, std::string_view manifestKey);
    // Суммирует размеры файлов сборки в байтах с проверкой переполнения.
    static std::uint64_t bundleSize(const Bundle& artifacts);

private:
    std::string name_;
    Bytes blob_;
    std::string checksum_;
    std::string manifestKey_;
    std::uint64_t byteSize_;
};

} // namespace gamedev
