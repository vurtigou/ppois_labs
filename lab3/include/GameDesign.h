#pragma once

#include "GameLevel.h"
#include "Quest.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace gamedev {

// Хранит уровни и квесты, задаёт порядок прохождения и проверяет доступность маршрутов.
class GameDesign {
public:
    // Создаёт описание игры для проекта с указанным идентификатором.
    explicit GameDesign(std::string projectId);
    // Запрещает создание копии дизайна игры.
    GameDesign(const GameDesign&) = delete;
    // Запрещает копирующее присваивание для дизайна игры.
    GameDesign& operator=(const GameDesign&) = delete;

    // Возвращает идентификатор проекта.
    const std::string& projectId() const noexcept;
    // Возвращает текущий номер версии дизайна.
    int version() const noexcept;
    // Возвращает зарегистрированные уровни по их идентификаторам.
    const std::map<std::string, GameLevel>& levels() const noexcept;
    // Возвращает зарегистрированные квесты по их идентификаторам.
    const std::map<std::string, Quest>& quests() const noexcept;
    // Возвращает идентификатор стартового уровня, если он выбран.
    const std::optional<std::string>& startingLevelId() const noexcept;
    // Возвращает порядок прохождения уровней.
    const std::vector<std::string>& levelOrder() const noexcept;
    // Возвращает набор флагов, действующих при проверке дизайна.
    const std::set<std::string>& designFlags() const noexcept;

    // Добавляет уровень с уникальным идентификатором и возвращает ссылку на сохранённый уровень.
    GameLevel& registerLevel(GameLevel&& level);
    // Добавляет квест с уникальным идентификатором и возвращает ссылку на сохранённый квест.
    const Quest& registerQuest(Quest quest);
    // Задаёт идентификатор уровня, с которого начинается кампания.
    void setStartingLevel(std::string levelId);
    // Сохраняет порядок прохождения уровней кампании.
    void setLevelOrder(std::vector<std::string> order);
    // Заменяет набор флагов, определяющих доступность переходов при проверке дизайна.
    void setDesignFlags(std::set<std::string> flags);
    // Увеличивает номер версии дизайна на единицу.
    void advanceVersion();

    // Проверяет порядок уровней, наличие маршрутов от входа до выхода и корректность целей квестов.
    void validatePlayableDesign() const;
    // Оценивает длительность кампании в минутах по маршрутам и обязательным боям при заданной сложности.
    double estimateCampaignMinutes(double difficulty, double playerDamagePerSecond) const;

private:
    // Проверяет, что кампания начинается с выбранного уровня и включает все обязательные уровни.
    void validateLevelOrder() const;
    // Проверяет зависимости целей квестов и принадлежность их зон зарегистрированным уровням.
    void validateQuestZones() const;

    std::string projectId_;
    int version_{1};
    std::map<std::string, GameLevel> levels_;
    std::map<std::string, Quest> quests_;
    std::optional<std::string> startingLevelId_;
    std::vector<std::string> levelOrder_;
    std::set<std::string> designFlags_;
};

} // namespace gamedev
