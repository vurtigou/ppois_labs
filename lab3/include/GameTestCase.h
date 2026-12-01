#pragma once

#include "BuildManifest.h"

#include <optional>
#include <set>
#include <string>

namespace gamedev {

using TestMetric = BuildMetric;
enum class MetricComparator { AtLeast, AtMost, Between };

class GameTestCase {
public:
    struct Judgment {
        bool passed;
        double deviation;
        std::optional<double> violatedBound;
    };

    GameTestCase(std::string id, std::string title, std::set<std::string> tags, TestMetric metric,
                 MetricComparator comparator, std::optional<double> lowerBound, std::optional<double> upperBound,
                 std::set<std::string> watchedPaths = {}, std::set<std::string> watchedAssetIds = {});

    const std::string& id() const noexcept;
    const std::string& title() const noexcept;
    const std::set<std::string>& tags() const noexcept;
    TestMetric metric() const noexcept;
    bool operator==(const GameTestCase& other) const;

    bool isAffectedBy(const BuildManifest::Difference& manifestDiff) const;
    Judgment judgeMeasurement(double value) const;

private:
    void validateBounds() const;

    std::string id_;
    std::string title_;
    std::set<std::string> tags_;
    TestMetric metric_;
    MetricComparator comparator_;
    std::optional<double> lowerBound_;
    std::optional<double> upperBound_;
    std::set<std::string> watchedPaths_;
    std::set<std::string> watchedAssetIds_;
};

} // namespace gamedev
