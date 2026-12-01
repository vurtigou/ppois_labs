#include "GameTestCase.h"

#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace gamedev {
namespace {

bool watches(const std::set<std::string>& watched, const std::set<std::string>& changed)
{
    return std::ranges::any_of(changed, [&](const auto& id) { return watched.contains(id); });
}

bool watchesPath(std::string_view pattern, std::string_view path)
{
    if (pattern.ends_with('/')) {
        return path.starts_with(pattern);
    }
    return path == pattern || (path.starts_with(pattern) && path[pattern.size()] == '/');
}

bool watchesPaths(const std::set<std::string>& watched, const std::set<std::string>& changed)
{
    return std::ranges::any_of(changed, [&](const auto& path) {
        return std::ranges::any_of(watched, [&](const auto& pattern) { return watchesPath(pattern, path); });
    });
}

bool validValue(double value) { return std::isfinite(value) && value >= 0.0; }

} // namespace

GameTestCase::GameTestCase(
    std::string id, std::string title, std::set<std::string> tags, TestMetric metric, MetricComparator comparator,
    std::optional<double> lowerBound, std::optional<double> upperBound,
    std::set<std::string> watchedPaths, std::set<std::string> watchedAssetIds)
    : id_(std::move(id)),
      title_(std::move(title)),
      tags_(std::move(tags)),
      metric_(metric),
      comparator_(comparator),
      lowerBound_(lowerBound),
      upperBound_(upperBound),
      watchedPaths_(std::move(watchedPaths)),
      watchedAssetIds_(std::move(watchedAssetIds))
{
    if (id_.empty() || title_.empty() || tags_.contains("") || watchedPaths_.contains("") || watchedAssetIds_.contains("")) {
        throw InvalidTestEvidenceError("A test case requires an ID, title and valid watch entries");
    }
    validateBounds();
}

const std::string& GameTestCase::id() const noexcept { return id_; }

const std::string& GameTestCase::title() const noexcept { return title_; }

const std::set<std::string>& GameTestCase::tags() const noexcept { return tags_; }

TestMetric GameTestCase::metric() const noexcept { return metric_; }

bool GameTestCase::operator==(const GameTestCase& other) const = default;

bool GameTestCase::isAffectedBy(const BuildManifest::Difference& diff) const
{
    return (diff.profileChanged && tags_.contains("profile")) ||
           (diff.designChanged && tags_.contains("design")) ||
           (diff.sourceRevisionChanged && tags_.contains("source")) ||
           diff.changedMetrics.contains(metric_) ||
           watchesPaths(watchedPaths_, diff.sourceFiles.added) || watchesPaths(watchedPaths_, diff.sourceFiles.removed) ||
           watchesPaths(watchedPaths_, diff.sourceFiles.modified) ||
           watches(watchedAssetIds_, diff.addedAssets) || watches(watchedAssetIds_, diff.removedAssets) ||
           watches(watchedAssetIds_, diff.modifiedAssets);
}

GameTestCase::Judgment GameTestCase::judgeMeasurement(double value) const
{
    if (!validValue(value)) {
        throw InvalidTestEvidenceError("A test measurement must be finite and nonnegative");
    }
    if (lowerBound_ && value < *lowerBound_) {
        return {false, *lowerBound_ - value, lowerBound_};
    }
    if (upperBound_ && value > *upperBound_) {
        return {false, value - *upperBound_, upperBound_};
    }
    return {true, 0.0, std::nullopt};
}

void GameTestCase::validateBounds() const
{
    const auto lowerRequired = comparator_ == MetricComparator::AtLeast || comparator_ == MetricComparator::Between;
    const auto upperRequired = comparator_ == MetricComparator::AtMost || comparator_ == MetricComparator::Between;
    if ((!lowerRequired && !upperRequired) ||
        lowerBound_.has_value() != lowerRequired || upperBound_.has_value() != upperRequired ||
        (lowerBound_ && !validValue(*lowerBound_)) || (upperBound_ && !validValue(*upperBound_)) ||
        (lowerBound_ && upperBound_ && *lowerBound_ > *upperBound_)) {
        throw InvalidTestEvidenceError("Test bounds do not match the selected comparison");
    }
}

} // namespace gamedev
