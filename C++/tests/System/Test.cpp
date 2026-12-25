#include <Titan/System/System.hpp>
#include "../Check.hpp"

int main()
{
    using namespace Titan::System;
    CHECK(FileSystem::GetWorkingDirectory() == std::filesystem::current_path());
    CHECK(std::filesystem::is_directory(FileSystem::GetExecutableDirectory()));
    CHECK(std::filesystem::is_directory(FileSystem::GetTemporaryDirectory()));
    Thread::Sleep(std::chrono::milliseconds(1));
    Thread::Yield();
    ExpectThrow<std::invalid_argument>([] { (void)Process::RunShell(""); });
    const auto result = Process::RunShell("echo titan");
    CHECK(result.exitCode == 0 && result.output.find("titan") != std::string::npos);
#ifdef _WIN32
    CHECK(Process::RunShell("exit /b 7").exitCode == 7);
#else
    const auto error = Process::RunShell("echo message >&2; exit 7");
    CHECK(error.exitCode == 7 && error.output == "message\n");
    CHECK(Process::RunShell("head -c 131072 /dev/zero").output.size() == 131072);
#endif
}
