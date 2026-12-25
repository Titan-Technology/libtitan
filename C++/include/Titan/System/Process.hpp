#pragma once

#include <string>

namespace Titan::System::Process {
    struct Result {
        int exitCode;
        std::string output;
    };

    // Invokes the platform shell. Only supply a trusted, complete command.
    [[nodiscard]] Result RunShell(const std::string& command);
}
