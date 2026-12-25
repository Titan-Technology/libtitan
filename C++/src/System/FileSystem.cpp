#include <Titan/System/FileSystem.hpp>

namespace Titan::System::FileSystem {
    std::filesystem::path GetWorkingDirectory() { return std::filesystem::current_path(); }
    std::filesystem::path GetTemporaryDirectory() { return std::filesystem::temp_directory_path(); }
}
