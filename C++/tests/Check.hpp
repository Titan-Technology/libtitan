#pragma once

#include <stdexcept>

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error(#condition); } while (false)

template<class Error, class Callable>
void ExpectThrow(Callable action)
{
    try {
        action();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error("Missing expected exception");
}
