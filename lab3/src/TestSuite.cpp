#include "TestSuite.h"

#include "GameBuild.h"
#include "exceptions.h"

#include <algorithm>
#include <utility>

namespace gamedev {

TestSuite::TestSuite(std::string id, std::string name, std::set<std::string> requiredTags, PerformanceBudget budget)
    : id_(std::move(id)), name_(std::move(name)), requiredTags_(std::move(requiredTags)), budget_(std::move(budget))
{
    if (id_.empty() || name_.empty() || requiredTags_.contains("")) {
        throw InvalidTestEvidenceError("A test suite requires an ID, name and valid required tags");
    }
}

const std::string& TestSuite::id() const noexcept { return id_; }

const PerformanceBudget& TestSuite::budget() const noexcept { return budget_; }

const TestRun::Cases& TestSuite::cases() const noexcept { return cases_; }

void TestSuite::registerCase(GameTestCase testCase)
{
    const auto id = testCase.id();
    if (!cases_.try_emplace(id, std::move(testCase)).second) {
        throw InvalidTestEvidenceError("The test suite already contains that case ID");
    }
}

std::set<std::string> TestSuite::selectTestsForChanges(
    const BuildManifest& currentManifest, const BuildManifest& previousManifest) const
{
    const auto diff = currentManifest.diffManifest(previousManifest);
    std::set<std::string> selected;
    for (const auto& [id, spec] : cases_) {
        const auto required = std::ranges::any_of(spec.tags(), [&](const auto& tag) { return requiredTags_.contains(tag); });
        if (required || spec.isAffectedBy(diff)) {
            selected.insert(id);
        }
    }
    return selected;
}

TestRun TestSuite::planTestRun(
    std::shared_ptr<const GameBuild> build, const std::set<std::string>& caseIds, std::string runId, std::chrono::sys_seconds now) const
{
    if (!build || build->manifest().profile().target() != budget_.target() || caseIds.empty()) {
        throw InvalidTestEvidenceError("A test run requires a matching target platform and a nonempty case selection");
    }
    TestRun::Cases planned;
    for (const auto& id : caseIds) {
        const auto test = cases_.find(id);
        if (test == cases_.end()) {
            throw InvalidTestEvidenceError("Unknown test case: " + id);
        }
        planned.emplace(id, test->second);
    }
    return TestRun(std::move(runId), std::move(build), std::move(planned), now);
}

} // namespace gamedev
