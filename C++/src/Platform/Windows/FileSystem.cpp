#include <Titan/System/FileSystem.hpp>

#include <string>
#include <system_error>
#include <windows.h>

namespace Titan::System::FileSystem {
    std::filesystem::path GetExecutableDirectory()
    {
        std::wstring path(512, L'\0');
        for (;;) {
            const auto size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
            if (!size) throw std::system_error(GetLastError(), std::system_category());
            if (size < path.size()) {
                path.resize(size);
                return std::filesystem::path(path).parent_path();
            }
            path.resize(2 * path.size());
        }
    }
}
