#pragma once

#include "ReleaseGate.h"

#include <memory>
#include <string>
#include <vector>

namespace gamedev {

class BugTracker;
class GameBuild;

enum class CandidateStatus { Pending, Approved, Rejected };

class ReleaseCandidate {
public:
    ReleaseCandidate(std::string id, std::string version, std::shared_ptr<const GameBuild> build,
                     std::vector<ReleaseGate> gates);

    const std::string& id() const noexcept;
    const std::string& version() const noexcept;
    const GameBuild& build() const noexcept;
    const std::vector<TestRun>& runs() const noexcept;
    const std::vector<ReleaseGate>& gates() const noexcept;
    CandidateStatus status() const noexcept;
    bool passedReleaseGates() const noexcept;

    void attachEvidence(const TestRun& run);
    std::vector<ReleaseGate::Assessment> evaluateCandidate(const BugTracker& tracker, const PerformanceBudget& budget);

private:
    std::string id_;
    std::string version_;
    std::shared_ptr<const GameBuild> build_;
    std::vector<TestRun> runs_;
    std::vector<ReleaseGate> gates_;
    CandidateStatus status_{CandidateStatus::Pending};
};

} // namespace gamedev
