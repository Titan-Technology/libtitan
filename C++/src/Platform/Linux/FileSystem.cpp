#include <Titan/System/FileSystem.hpp>

namespace Titan::System::FileSystem {
    std::filesystem::path GetExecutableDirectory()
    {
        return std::filesystem::read_symlink("/proc/self/exe").parent_path();
    }
}
