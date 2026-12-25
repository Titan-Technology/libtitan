#include <Titan/Interop/Interop.hpp>
#include "../Check.hpp"

#include <chrono>
#include <fstream>
#include <iterator>

int main()
{
    using namespace Titan::Interop::Python;
    namespace fs = std::filesystem;
    const auto run = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("titan-test-" + std::to_string(run));
    CHECK(fs::create_directory(dir));
    const auto path = dir / "version.txt";
    VersionInfo info{};
    info.companyName = "O'Brien\\Tech\nSA";
    info.productVersion = "1.2";
    info.fileVersion = "3.4.5.6";
    GenerateVersionFile(info, path);
    std::ifstream input(path, std::ios::binary);
    const std::string data(std::istreambuf_iterator<char>(input), {});
    input.close();
    CHECK(data.find("filevers=(3, 4, 5, 6)") != std::string::npos);
    CHECK(data.find("prodvers=(1, 2, 0, 0)") != std::string::npos);
    CHECK(data.find("O\\'Brien\\\\Tech\\x0aSA") != std::string::npos);
    for (auto bad : {"", "1..2", "3.", "1.2.3.4.5", "65536", "-1"}) {
        info.fileVersion = bad;
        ExpectThrow<std::invalid_argument>([&] { GenerateVersionFile(info, path); });
        CHECK(fs::file_size(path) == data.size());
    }
    fs::remove(path);
    fs::remove(dir);
}
