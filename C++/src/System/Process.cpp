#include <Titan/System/Process.hpp>
#include "Pipe.hpp"

#include <array>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <utility>

namespace Titan::System::Process {
    Result RunShell(const std::string& command)
    {
        if (command.empty() || command.find('\0') != std::string::npos)
            throw std::invalid_argument("Empty command or embedded NUL");
        const auto line = "(" + command + ") 2>&1";
        std::unique_ptr<std::FILE, decltype(&Detail::Close)> pipe(
            Detail::Open(line.c_str()), &Detail::Close);
        if (!pipe) throw std::runtime_error("Cannot open shell pipe");

        std::array<char, 4096> buffer{};
        std::string output;
        while (const auto n = std::fread(buffer.data(), 1, buffer.size(), pipe.get()))
            output.append(buffer.data(), n);
        if (std::ferror(pipe.get())) throw std::runtime_error("Cannot read shell output");
        const int status = Detail::Close(pipe.release());
        if (status < 0) throw std::runtime_error("Cannot obtain shell exit status");
        return {status, std::move(output)};
    }
}
