#pragma once

#include <stdexcept>

namespace gamedev {

class GameDevError : public std::runtime_error {
public:
    // Создаёт базовое исключение игровой студии с переданным сообщением.
    using std::runtime_error::runtime_error;
};

class ProjectConflictError : public GameDevError {
public:
    // Создаёт исключение с описанием конфликта идентификаторов, объектов или их принадлежности проекту.
    using GameDevError::GameDevError;
};

class CapacityExceededError : public GameDevError {
public:
    // Создаёт исключение с описанием нехватки рабочих часов или доступных сотрудников.
    using GameDevError::GameDevError;
};

class DependencyCycleError : public GameDevError {
public:
    // Создаёт исключение с описанием обнаруженного цикла зависимостей.
    using GameDevError::GameDevError;
};

class TaskTransitionError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимого изменения состояния задачи или спринта.
    using GameDevError::GameDevError;
};

class InvalidWorkLogError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в записи рабочего времени.
    using GameDevError::GameDevError;
};

class UnreachableZoneError : public GameDevError {
public:
    // Создаёт исключение с описанием проблемы с доступностью зоны или маршрута.
    using GameDevError::GameDevError;
};

class SpawnCapacityError : public GameDevError {
public:
    // Создаёт исключение с описанием нарушения ограничений появления врагов или планирования боя.
    using GameDevError::GameDevError;
};

class QuestRewardError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в целях квеста или выдаче наград.
    using GameDevError::GameDevError;
};

class InvalidAssetRevisionError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимой версии игрового ресурса.
    using GameDevError::GameDevError;
};

class AssetBudgetExceededError : public GameDevError {
public:
    // Создаёт исключение с описанием превышенного бюджета ресурсов.
    using GameDevError::GameDevError;
};

class ScenePlacementError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки при размещении объекта на сцене.
    using GameDevError::GameDevError;
};

class InvalidBuildProfileError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимых параметров платформы или профиля сборки.
    using GameDevError::GameDevError;
};

class BuildIntegrityError : public GameDevError {
public:
    // Создаёт исключение с описанием нарушения целостности данных сборки.
    using GameDevError::GameDevError;
};

class BuildJobStateError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимой операции над заданием сборки.
    using GameDevError::GameDevError;
};

class InvalidTestEvidenceError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в данных или результатах теста.
    using GameDevError::GameDevError;
};

class ReleaseBlockedError : public GameDevError {
public:
    // Создаёт исключение с указанием причины блокировки операции выпуска.
    using GameDevError::GameDevError;
};

class RolloutSampleError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в наблюдениях за поэтапным выпуском.
    using GameDevError::GameDevError;
};

} // namespace gamedev
