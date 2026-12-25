#include <Titan/Core/Time.hpp>

#include <ctime>
#include <stdexcept>

namespace Titan::Core::Time {
    namespace {
        std::string Format(const char* pattern)
        {
            const auto instant = std::chrono::system_clock::to_time_t(Now());
            std::tm local{};
#ifdef _WIN32
            if (localtime_s(&local, &instant) != 0)
#else
            if (!localtime_r(&instant, &local))
#endif
                throw std::runtime_error("Cannot convert local time");

            char buffer[80]{};
            if (!std::strftime(buffer, sizeof buffer, pattern, &local))
                throw std::runtime_error("Cannot format local time");
            return buffer;
        }
    }

    std::chrono::system_clock::time_point Now() { return std::chrono::system_clock::now(); }
    std::string GetCurrentTime() { return Format("%H:%M:%S"); }
    std::string GetCurrentDate() { return Format("%Y-%m-%d"); }
    std::string GetCurrentDateTime() { return Format("%Y-%m-%d %H:%M:%S"); }
}
