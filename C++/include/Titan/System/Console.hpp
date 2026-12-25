#pragma once

#include <string_view>

namespace Titan::System::Console {
    void Write(std::string_view text);
    void WriteLine(std::string_view text);
    void Clear();
    int ReadKey(bool echo = false);
}
