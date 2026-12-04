#pragma once

#include <memory>
#include <optional>

namespace gamedev {

class ReleaseCandidate;

enum class RolloutStatus { Active, Paused, Completed, Cancelled };

// Увеличивает охват новой версии или ставит выпуск на паузу в зависимости от доли ошибок.
class ReleaseRollout {
public:
    // Начинает выпуск одобренной версии с заданной долей аудитории и порогом ошибок.
    ReleaseRollout(std::shared_ptr<const ReleaseCandidate> candidate, int initialPercent,
                   int stepPercent, double maxErrorRate, int minSampleSize);

    // Возвращает кандидата, которого распространяют через канал.
    const std::shared_ptr<const ReleaseCandidate>& candidate() const noexcept;
    // Возвращает текущий процент аудитории, для которого открыта версия.
    int exposurePercent() const noexcept;
    // Возвращает число наблюдений в последней принятой выборке.
    int sampleSize() const noexcept;
    // Возвращает долю ошибок в последней принятой выборке, если она была.
    std::optional<double> lastErrorRate() const noexcept;
    // Возвращает текущее состояние поэтапного выпуска.
    RolloutStatus status() const noexcept;

    // При допустимой доле ошибок увеличивает охват на один шаг, а при превышении порога приостанавливает выпуск.
    RolloutStatus advanceRollout(int errorCount, int observationCount);
    // Вычисляет долю ошибок в выборке и приостанавливает активный выпуск, если порог превышен.
    bool pauseOnRegression(int errorCount, int observationCount);

private:
    friend class ReleaseChannel;

    // Отменяет поэтапный выпуск и сбрасывает охват аудитории до нуля.
    void cancel() noexcept;

    std::shared_ptr<const ReleaseCandidate> candidate_;
    int exposurePercent_;
    int stepPercent_;
    double maxErrorRate_;
    int sampleSize_{};
    std::optional<double> lastErrorRate_;
    int minSampleSize_;
    RolloutStatus status_{RolloutStatus::Active};
};

} // namespace gamedev
