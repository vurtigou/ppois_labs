#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace gamedev {

// Хранит байты одной версии ресурса и проверяет их по размеру и хешу.
class AssetRevision {
public:
    enum class Codec { Raw, RunLength };

    using Bytes = std::vector<std::uint8_t>;
    using Selection = std::map<std::string, std::shared_ptr<const AssetRevision>>;

    // Создаёт версию ресурса и вычисляет размер и хеш её содержимого.
    AssetRevision(std::string assetId, int version, std::chrono::sys_seconds createdAt, Bytes content);
    // Создаёт версию ресурса с переданными размером и хешем для последующей проверки содержимого.
    AssetRevision(std::string assetId,
                  int version,
                  std::string contentHash,
                  std::uint64_t byteSize,
                  std::chrono::sys_seconds createdAt,
                  Bytes content);

    // Возвращает идентификатор ресурса, которому принадлежит версия.
    const std::string& assetId() const noexcept;
    // Возвращает номер версии ресурса.
    int version() const noexcept;
    // Возвращает сохранённый хеш содержимого.
    const std::string& contentHash() const noexcept;
    // Возвращает сохранённый размер в байтах.
    std::uint64_t byteSize() const noexcept;
    // Возвращает время создания версии.
    std::chrono::sys_seconds createdAt() const noexcept;
    // Возвращает байты содержимого версии.
    const Bytes& content() const noexcept;

    // Вычисляет хеш переданной последовательности байтов.
    static std::string hashContent(std::span<const std::uint8_t> content);
    // Сверяет сохранённый размер и хеш версии с фактическими байтами.
    bool verifyContent() const;
    // Создаёт следующую версию ресурса, кодируя содержимое выбранным способом.
    AssetRevision repack(Codec codec, std::chrono::sys_seconds onDate) const;

private:
    // Проверяет наличие идентификатора ресурса и положительный номер версии.
    void validateIdentity() const;

    std::string assetId_;
    int version_;
    std::string contentHash_;
    std::uint64_t byteSize_;
    std::chrono::sys_seconds createdAt_;
    Bytes content_;
};

} // namespace gamedev
