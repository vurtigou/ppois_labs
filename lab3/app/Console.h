#ifndef GAMEDEV_APP_CONSOLE_H
#define GAMEDEV_APP_CONSOLE_H

#include "BuildProfile.h"
#include "GameStudio.h"
#include "ReleaseChannel.h"
#include "TestSuite.h"

#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace gamedev {
class GameLevel;
}

// Показывает меню и передаёт действия пользователя классам модели игры.
class Console {
public:
    // Подготавливает демонстрационный проект, тесты и канал выпуска для работы через меню.
    Console();
    // Запускает главное меню и обрабатывает выбор пользователя до выхода.
    void run();

private:
    struct MenuItem {
        std::string_view label;
        void (Console::*action)();
    };

    // Показывает пункты меню и вызывает выбранное действие, пока пользователь не вернётся назад.
    void runMenu(std::string_view title, std::initializer_list<MenuItem> menu, std::string_view back = "Назад");

    // Открывает меню управления задачами команды.
    void planning();
    // Запрашивает параметры задачи и добавляет её в бэклог проекта.
    void addTask();
    // Показывает задачи с их оценками, статусами, исполнителями и зависимостями.
    void listTasks();
    // Запрашивает идентификатор и находит соответствующую задачу в бэклоге проекта.
    std::shared_ptr<gamedev::DevTask> askTask(std::string_view prompt);
    // Запрашивает две задачи и задаёт, какую из них нужно завершить первой.
    void linkTasks();
    // При необходимости подбирает исполнителя и запускает работу над выбранной задачей.
    void startTask();
    // Запрашивает подтверждения выбранных проверяющих и завершает задачу.
    void finishTask();

    // Открывает меню управления зонами уровня и маршрутами.
    void design();
    // Показывает зоны уровня и переходы между ними.
    void listZones();
    // Запрашивает параметры зоны и регистрирует её на уровне.
    void addZone();
    // Запрашивает зоны, время пути и условие доступа, затем создаёт направленный переход.
    void connectZones();
    // Включает или выключает указанный пользователем флаг доступности переходов.
    void toggleFlag();
    // Показывает кратчайший по времени доступный маршрут между выбранными зонами.
    void findRoute();

    // Открывает меню каталога ресурсов и объектов сцены.
    void resources();
    // Показывает ресурсы каталога и координаты размещённых на сцене объектов.
    void listResources();
    // Читает выбранный пользователем файл и регистрирует его как первую версию ресурса.
    void addResource();
    // Запрашивает данные объекта и размещает его на сцене с выбранным ресурсом.
    void placeObject();
    // Подсчитывает использование ресурсов текущей сцены и проверяет его по бюджету каталога.
    void checkBudget();

    // Открывает меню очереди и результатов сборки проекта.
    void builds();
    // Запрашивает данные для сборки и ставит новое задание в очередь проекта.
    void queueBuild();
    // Запускает следующее готовое задание из очереди и показывает результат.
    void runBuild();
    // Показывает состояние очереди и список готовых сборок проекта.
    void listBuilds();

    // Открывает меню тестирования, публикации и отката выпусков.
    void releases();
    // Запрашивает показатели выбранной сборки и сохраняет завершённый тестовый прогон с результатами.
    void measureBuild();
    // Запрашивает версию и начальный охват, затем отправляет проверенную сборку на публикацию в канал.
    void publishBuild();
    // Принимает число наблюдений и ошибок и обновляет состояние поэтапного выпуска.
    void observeRelease();
    // Показывает стабильную версию канала и текущее состояние поэтапного выпуска.
    void showRelease();
    // Выполняет откат канала и показывает результат пользователю.
    void rollbackRelease();

    gamedev::GameStudio studio_;
    gamedev::GameProject& project_;
    gamedev::GameLevel& level_;
    gamedev::BuildProfile profile_;
    gamedev::TestSuite suite_;
    gamedev::ReleaseChannel channel_;
    std::map<std::string, std::string> taskTitles_;
    std::map<std::string, gamedev::TestRun> runs_;
};

#endif
