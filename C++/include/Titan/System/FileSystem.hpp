#pragma once

#include <filesystem>

namespace Titan::System::FileSystem {
    [[nodiscard]] std::filesystem::path GetWorkingDirectory();
    [[nodiscard]] std::filesystem::path GetExecutableDirectory();
    [[nodiscard]] std::filesystem::path GetTemporaryDirectory();
}
