#pragma once

#include <chrono>
#include <map>
#include <set>
#include <string>

namespace gamedev {

class SourceRevision {
public:
    using Files = std::map<std::string, std::string>;

    struct FileDiff {
        std::set<std::string> added;
        std::set<std::string> removed;
        std::set<std::string> modified;
    };

    SourceRevision(std::string commitId, Files files, std::chrono::sys_seconds committedAt);
    SourceRevision(std::string commitId, std::string contentHash, Files files, std::chrono::sys_seconds committedAt);

    const std::string& commitId() const noexcept;
    const std::string& contentHash() const noexcept;
    const Files& files() const noexcept;
    std::chrono::sys_seconds committedAt() const noexcept;

    FileDiff diffSourceFiles(const SourceRevision& baseRevision) const;
    bool verifySourceHash() const;

private:
    static Files normalizeFiles(const Files& files);
    static std::string calculateHash(const Files& files);

    std::string commitId_;
    std::string contentHash_;
    Files files_;
    std::chrono::sys_seconds committedAt_;
};

} // namespace gamedev
