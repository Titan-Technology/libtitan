#include <Titan/System/Console.hpp>

#include <iostream>

namespace Titan::System::Console {
    void Write(std::string_view text) { std::cout << text << std::flush; }
    void WriteLine(std::string_view text) { std::cout << text << '\n'; }
}
