// Ошибки, которые модель сообщает при нарушении правил проекта, сборки и выпуска.
#pragma once

#include <stdexcept>

namespace gamedev {

// Общий базовый тип ошибок предметной области.
class GameDevError : public std::runtime_error {
public:
    // Создаёт базовое исключение игровой студии с переданным сообщением.
    using std::runtime_error::runtime_error;
};

// Указывает на конфликт проекта, идентификатора или принадлежности объекта.
class ProjectConflictError : public GameDevError {
public:
    // Создаёт исключение с описанием конфликта идентификаторов, объектов или их принадлежности проекту.
    using GameDevError::GameDevError;
};

// Не хватает часов или сотрудников либо превышен лимит размера установки.
class CapacityExceededError : public GameDevError {
public:
    // Создаёт исключение с описанием нехватки рабочих часов или доступных сотрудников.
    using GameDevError::GameDevError;
};

// Предупреждает, что зависимость замкнула бы цикл.
class DependencyCycleError : public GameDevError {
public:
    // Создаёт исключение с описанием обнаруженного цикла зависимостей.
    using GameDevError::GameDevError;
};

// Показывает, что текущий статус не допускает действие над задачей, спринтом или дефектом.
class TaskTransitionError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимого изменения состояния задачи или спринта.
    using GameDevError::GameDevError;
};

// Запись рабочего времени задана неверно, повторяется или пересекается с другой.
class InvalidWorkLogError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в записи рабочего времени.
    using GameDevError::GameDevError;
};

// Обозначает недоступную зону, отсутствующий маршрут или ошибку в порядке уровней.
class UnreachableZoneError : public GameDevError {
public:
    // Создаёт исключение с описанием проблемы с доступностью зоны или маршрута.
    using GameDevError::GameDevError;
};

// Сообщает, что точка появления или боевой эпизод не укладывается в ограничения.
class SpawnCapacityError : public GameDevError {
public:
    // Создаёт исключение с описанием нарушения ограничений появления врагов или планирования боя.
    using GameDevError::GameDevError;
};

// Указывает на некорректную цель, таблицу наград или попытку получить награду в недопустимый момент.
class QuestRewardError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в целях квеста или выдаче наград.
    using GameDevError::GameDevError;
};

// Обозначает повреждённую, неподходящую или отсутствующую ревизию ресурса.
class InvalidAssetRevisionError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимой версии игрового ресурса.
    using GameDevError::GameDevError;
};

// Показывает превышение ограничения на размер ресурсов или объём памяти.
class AssetBudgetExceededError : public GameDevError {
public:
    // Создаёт исключение с описанием превышенного бюджета ресурсов.
    using GameDevError::GameDevError;
};

// Обозначает нарушение правил размещения или перемещения объекта на сцене.
class ScenePlacementError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки при размещении объекта на сцене.
    using GameDevError::GameDevError;
};

// Указывает на некорректную или неподдерживаемую настройку сборки.
class InvalidBuildProfileError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимых параметров платформы или профиля сборки.
    using GameDevError::GameDevError;
};

// Сообщает об ошибке целостности сборки, её метаданных или артефактов.
class BuildIntegrityError : public GameDevError {
public:
    // Создаёт исключение с описанием нарушения целостности данных сборки.
    using GameDevError::GameDevError;
};

// Означает, что статус заявки не позволяет выполнить требуемое действие.
class BuildJobStateError : public GameDevError {
public:
    // Создаёт исключение с описанием недопустимой операции над заданием сборки.
    using GameDevError::GameDevError;
};

// Обозначает недопустимое измерение, прогон или подтверждение исправления.
class InvalidTestEvidenceError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в данных или результатах теста.
    using GameDevError::GameDevError;
};

// Сообщает, что версия не может быть выпущена либо запрошенный откат недоступен.
class ReleaseBlockedError : public GameDevError {
public:
    // Создаёт исключение с указанием причины блокировки операции выпуска.
    using GameDevError::GameDevError;
};

// Указывает на неверные параметры развёртывания или некорректную выборку наблюдений.
class RolloutSampleError : public GameDevError {
public:
    // Создаёт исключение с описанием ошибки в наблюдениях за поэтапным выпуском.
    using GameDevError::GameDevError;
};

} // namespace gamedev
