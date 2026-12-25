#include <Titan/System/Console.hpp>

#include <cerrno>
#include <cstdio>
#include <system_error>
#include <termios.h>
#include <unistd.h>

namespace Titan::System::Console {
    void Clear() { Write("\033[2J\033[H"); }

    int ReadKey(bool echo)
    {
        if (!isatty(STDIN_FILENO)) return std::getchar();
        termios saved{};
        if (tcgetattr(STDIN_FILENO, &saved) != 0)
            throw std::system_error(errno, std::generic_category(), "tcgetattr");
        auto raw = saved;
        raw.c_lflag &= ~(ICANON | ECHO);
        if (echo) raw.c_lflag |= ECHO;
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
            throw std::system_error(errno, std::generic_category(), "tcsetattr");
        const int key = std::getchar();
        int result;
        do {
            result = tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        } while (result < 0 && errno == EINTR);
        if (result < 0) throw std::system_error(errno, std::generic_category(), "restore terminal");
        return key;
    }
}
