#include "Console.h"

#include <exception>
#include <iostream>

int main()
{
    try {
        std::cin.exceptions(std::ios::failbit | std::ios::badbit);
        Console{}.run();
        return 0;
    } catch (const std::ios_base::failure& error) {
        if (std::cin.eof()) {
            return 0;
        }
        std::cerr << "Ошибка ввода: " << error.what() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Ошибка запуска: " << error.what() << '\n';
    }
    return 1;
}
