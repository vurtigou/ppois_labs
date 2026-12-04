// Общие проверки для тестов третьей лабораторной.
#pragma once

#include <source_location>
#include <stdexcept>
#include <string>

namespace lab3test {

inline int checks = 0;

// Засчитывает проверку и сообщает её выражение и место в коде при ошибке.
inline void check(bool condition, const char* expression,
                  const std::source_location& location = std::source_location::current())
{
    ++checks;
    if (!condition) {
        throw std::runtime_error(std::string(location.file_name()) + ":" + std::to_string(location.line()) + ": " + expression);
    }
}

// Засчитывает проверку, если действие выбросило ожидаемое исключение.
template <class Error, class Operation>
void expectError(Operation operation, const std::source_location& location = std::source_location::current())
{
    try {
        operation();
    } catch (const Error&) {
        ++checks;
        return;
    }
    check(false, "Expected a domain exception", location);
}

} // namespace lab3test

#define CHECK(...) ::lab3test::check(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__)
