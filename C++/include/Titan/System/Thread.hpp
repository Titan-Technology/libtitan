#pragma once

#include <chrono>

namespace Titan::System::Thread {
    void Sleep(std::chrono::milliseconds duration);
    void Yield() noexcept;
    [[nodiscard]] unsigned HardwareConcurrency() noexcept;
}
