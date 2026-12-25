#pragma once

#include <cstdio>

namespace Titan::System::Process::Detail {
    std::FILE* Open(const char* line);
    int Close(std::FILE* pipe) noexcept;
}
