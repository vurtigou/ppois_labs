#pragma once

#include "BuildManifest.h"

#include <optional>
#include <set>
#include <string>

namespace gamedev {

using TestMetric = BuildMetric;
enum class MetricComparator { AtLeast, AtMost, Between };

// Задаёт, что измеряет один тест и какие значения считаются допустимыми.
class GameTestCase {
public:
    struct Judgment {
        bool passed;
        double deviation;
        std::optional<double> violatedBound;
    };

    // Задаёт метрику, допустимые границы измерения и условия выбора теста.
    GameTestCase(std::string id, std::string title, std::set<std::string> tags, TestMetric metric,
                 MetricComparator comparator, std::optional<double> lowerBound, std::optional<double> upperBound,
                 std::set<std::string> watchedPaths = {}, std::set<std::string> watchedAssetIds = {});

    // Возвращает идентификатор теста.
    const std::string& id() const noexcept;
    // Возвращает заголовок теста.
    const std::string& title() const noexcept;
    // Возвращает теги теста.
    const std::set<std::string>& tags() const noexcept;
    // Возвращает метрику, которую оценивает тест.
    TestMetric metric() const noexcept;
    // Сравнивает все параметры двух тестов, включая метрику, границы и условия выбора.
    bool operator==(const GameTestCase& other) const;

    // Проверяет, затрагивают ли изменения манифеста файлы, ресурсы, метрику или категории, отслеживаемые тестом.
    bool isAffectedBy(const BuildManifest::Difference& manifestDiff) const;
    // Сравнивает измеренное значение с границами теста и возвращает результат и величину отклонения.
    Judgment judgeMeasurement(double value) const;

private:
    // Проверяет наличие и порядок границ, необходимых для выбранного способа сравнения.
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
