#include "TestResult.h"

#include "exceptions.h"

#include <utility>

namespace gamedev {

TestResult::TestResult(GameTestCase caseSpec, double value, std::chrono::sys_seconds measuredAt)
    : caseSpec_(std::move(caseSpec)), value_(value), deviation_(0.0), passed_(false), measuredAt_(measuredAt)
{
    const auto judgment = caseSpec_.judgeMeasurement(value_);
    deviation_ = judgment.deviation;
    passed_ = judgment.passed;
}

const GameTestCase& TestResult::caseSpec() const noexcept { return caseSpec_; }

double TestResult::value() const noexcept { return value_; }

double TestResult::deviation() const noexcept { return deviation_; }

bool TestResult::passed() const noexcept { return passed_; }

std::chrono::sys_seconds TestResult::measuredAt() const noexcept { return measuredAt_; }

TestResult::BaselineDifference TestResult::compareBaseline(const TestResult& baseline) const
{
    if (caseSpec_ != baseline.caseSpec_) {
        throw InvalidTestEvidenceError("Baseline comparison requires the same test specification");
    }
    return {value_ - baseline.value_, passed_ != baseline.passed_};
}

TestResult::NormalizedDeviation TestResult::normalizeDeviation() const
{
    const auto bound = caseSpec_.judgeMeasurement(value_).violatedBound;
    if (!bound || *bound == 0.0) {
        return {deviation_, std::nullopt};
    }
    return {deviation_, deviation_ / *bound};
}

} // namespace gamedev
