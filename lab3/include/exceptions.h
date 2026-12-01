#pragma once

#include <stdexcept>

namespace gamedev {

class GameDevError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ProjectConflictError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class CapacityExceededError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class DependencyCycleError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class TaskTransitionError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class InvalidWorkLogError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class UnreachableZoneError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class SpawnCapacityError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class QuestRewardError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class InvalidAssetRevisionError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class AssetBudgetExceededError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class ScenePlacementError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class InvalidBuildProfileError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class BuildIntegrityError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class BuildJobStateError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class InvalidTestEvidenceError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class ReleaseBlockedError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

class RolloutSampleError : public GameDevError {
public:
    using GameDevError::GameDevError;
};

} // namespace gamedev
