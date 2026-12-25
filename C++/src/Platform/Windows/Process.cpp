#include "../../System/Pipe.hpp"

namespace Titan::System::Process::Detail {
    std::FILE* Open(const char* line) { return ::_popen(line, "rb"); }
    int Close(std::FILE* pipe) noexcept { return ::_pclose(pipe); }
}
