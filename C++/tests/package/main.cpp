#include <Titan/Titan.hpp>

int main()
{
    if (Titan::Core::Random::Integer(7, 7) != 7) return 1;
    if (Titan::Math::Prime::CountUpTo(10) != 4) return 2;
    if (Titan::System::FileSystem::GetWorkingDirectory().empty()) return 3;
    if (Titan::AI::Text::Tokenize("hello world").size() != 2) return 4;
#if TITAN_ENABLE_SECURITY
    using namespace Titan::Security::Encryption;
    const auto key = GenerateKey();
    if (Decrypt(Encrypt("example", key), key) != "example") return 5;
#endif
    return 0;
}
