#include "../../System/Pipe.hpp"

#include <sys/wait.h>

namespace Titan::System::Process::Detail {
    std::FILE* Open(const char* line) { return ::popen(line, "r"); }
    int Close(std::FILE* pipe) noexcept
    {
        const int status = ::pclose(pipe);
        if (status == -1) return -1;
        if (WIFEXITED(status)) return WEXITSTATUS(status);
        if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
        return -1;
    }
}
