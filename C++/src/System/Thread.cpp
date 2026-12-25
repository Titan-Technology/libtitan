#include <Titan/System/Thread.hpp>

#include <thread>

namespace Titan::System::Thread {
    void Sleep(std::chrono::milliseconds duration) { std::this_thread::sleep_for(duration); }
    void Yield() noexcept { std::this_thread::yield(); }
    unsigned HardwareConcurrency() noexcept { return std::thread::hardware_concurrency(); }
}
