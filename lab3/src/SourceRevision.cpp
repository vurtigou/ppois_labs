#include "SourceRevision.h"

#include "AssetRevision.h"
#include "exceptions.h"

#include <algorithm>
#include <string_view>
#include <utility>
#include <vector>

namespace gamedev {
namespace {

std::string normalizePath(std::string path)
{
    std::ranges::replace(path, '\\', '/');
    if (path.empty() || path.front() == '/' || path.find('\0') != std::string::npos || path.find(':') != std::string::npos) {
        throw BuildIntegrityError("Source files require portable paths relative to the project root");
    }

    std::vector<std::string_view> parts;
    const std::string_view view(path);
    for (std::size_t offset = 0; offset < view.size();) {
        const auto delimiter = view.find('/', offset);
        const auto part = view.substr(offset, delimiter - offset);
        offset = delimiter == std::string_view::npos ? view.size() : delimiter + 1;
        if (part == "..") {
            if (parts.empty()) {
                throw BuildIntegrityError("A source path cannot point outside the project root");
            }
            parts.pop_back();
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
    }

    std::string normalized;
    for (const auto part : parts) {
        if (!normalized.empty()) {
            normalized += '/';
        }
        normalized.append(part);
    }
    if (normalized.empty()) {
        throw BuildIntegrityError("A source path must name a file");
    }
    return normalized;
}

void appendField(std::string& serial, const std::string& field)
{
    serial += std::to_string(field.size());
    serial += ':';
    serial += field;
}

} // namespace

SourceRevision::SourceRevision(std::string commitId, Files files, std::chrono::sys_seconds committedAt)
    : SourceRevision(std::move(commitId), {}, std::move(files), committedAt)
{
    contentHash_ = calculateHash(files_);
}

SourceRevision::SourceRevision(std::string commitId, std::string contentHash, Files files, std::chrono::sys_seconds committedAt)
    : commitId_(std::move(commitId)),
      contentHash_(std::move(contentHash)),
      files_(normalizeFiles(files)),
      committedAt_(committedAt)
{
    if (commitId_.empty()) {
        throw BuildIntegrityError("A source revision requires a commit ID");
    }
}

const std::string& SourceRevision::commitId() const noexcept { return commitId_; }

const std::string& SourceRevision::contentHash() const noexcept { return contentHash_; }

const SourceRevision::Files& SourceRevision::files() const noexcept { return files_; }

std::chrono::sys_seconds SourceRevision::committedAt() const noexcept { return committedAt_; }

SourceRevision::FileDiff SourceRevision::diffSourceFiles(const SourceRevision& baseRevision) const
{
    FileDiff difference;
    for (const auto& [path, hash] : files_) {
        const auto old = baseRevision.files_.find(path);
        if (old == baseRevision.files_.end()) {
            difference.added.insert(path);
        } else if (old->second != hash) {
            difference.modified.insert(path);
        }
    }
    for (const auto& previous : baseRevision.files_) {
        if (!files_.contains(previous.first)) {
            difference.removed.insert(previous.first);
        }
    }
    return difference;
}

bool SourceRevision::verifySourceHash() const
{
    return contentHash_ == calculateHash(normalizeFiles(files_));
}

SourceRevision::Files SourceRevision::normalizeFiles(const Files& files)
{
    Files normalized;
    for (const auto& [path, hash] : files) {
        if (hash.empty() || !normalized.emplace(normalizePath(path), hash).second) {
            throw BuildIntegrityError("Source files require nonempty hashes and distinct normalized paths");
        }
    }
    return normalized;
}

std::string SourceRevision::calculateHash(const Files& files)
{
    std::string serial;
    for (const auto& [path, hash] : files) {
        appendField(serial, path);
        appendField(serial, hash);
    }
    return AssetRevision::hashContent(AssetRevision::Bytes(serial.begin(), serial.end()));
}

} // namespace gamedev
