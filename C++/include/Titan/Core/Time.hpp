#pragma once

#include <chrono>
#include <string>

namespace Titan::Core::Time {
    [[nodiscard]] std::chrono::system_clock::time_point Now();
    [[nodiscard]] std::string GetCurrentTime();
    [[nodiscard]] std::string GetCurrentDate();
    [[nodiscard]] std::string GetCurrentDateTime();
}
