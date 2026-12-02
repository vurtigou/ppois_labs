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

class Console {
public:
    Console();
    void run();

private:
    struct MenuItem {
        std::string_view label;
        void (Console::*action)();
    };

    void runMenu(std::string_view title, std::initializer_list<MenuItem> menu, std::string_view back = "Назад");

    void planning();
    void addTask();
    void listTasks();
    std::shared_ptr<gamedev::DevTask> askTask(std::string_view prompt);
    void linkTasks();
    void startTask();
    void finishTask();

    void design();
    void listZones();
    void addZone();
    void connectZones();
    void toggleFlag();
    void findRoute();

    void resources();
    void listResources();
    void addResource();
    void placeObject();
    void checkBudget();

    void builds();
    void queueBuild();
    void runBuild();
    void listBuilds();

    void releases();
    void measureBuild();
    void publishBuild();
    void observeRelease();
    void showRelease();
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
