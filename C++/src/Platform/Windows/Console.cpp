#include <Titan/System/Console.hpp>

#include <conio.h>
#include <cstdio>
#include <io.h>
#include <stdexcept>
#include <windows.h>

namespace Titan::System::Console {
    int ReadKey(bool echo)
    {
        if (!_isatty(_fileno(stdin))) return std::getchar();
        return echo ? _getche() : _getch();
    }

    void Clear()
    {
        const auto handle = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(handle, &info))
            throw std::runtime_error("No Windows console");
        const DWORD cells = static_cast<DWORD>(info.dwSize.X) * info.dwSize.Y;
        const COORD origin{0, 0};
        DWORD written{};
        if (!FillConsoleOutputCharacterW(handle, L' ', cells, origin, &written) ||
            !FillConsoleOutputAttribute(handle, info.wAttributes, cells, origin, &written) ||
            !SetConsoleCursorPosition(handle, origin))
            throw std::runtime_error("Cannot clear the console");
    }
}
