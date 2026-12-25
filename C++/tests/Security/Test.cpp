#include <Titan/Security/Security.hpp>
#include "../Check.hpp"

int main()
{
    using namespace Titan::Security::Encryption;
    const auto key = GenerateKey();
    const std::string data("Titan\0Test", 10);
    const auto encoded = Encrypt(data, key);
    CHECK(Decrypt(encoded, key) == data);
    CHECK(Decrypt(Encrypt("", key), key).empty());
    ExpectThrow<std::runtime_error>([&] { (void)Decrypt(encoded, GenerateKey()); });
    ExpectThrow<std::runtime_error>([&] { (void)Decrypt("short", key); });
}
