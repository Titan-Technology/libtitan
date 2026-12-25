#pragma once

#include <array>
#include <string>
#include <string_view>

namespace Titan::Security::Encryption {
    using Key = std::array<unsigned char, 32>;

    [[nodiscard]] Key GenerateKey();
    // Binary result contains a nonce, ciphertext and authentication tag.
    [[nodiscard]] std::string Encrypt(std::string_view plaintext, const Key& key);
    // Throws std::runtime_error on malformed input or authentication failure.
    [[nodiscard]] std::string Decrypt(std::string_view message, const Key& key);
}
