#include <Titan/Security/Encryption.hpp>

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>

#include <climits>
#include <memory>
#include <stdexcept>

namespace Titan::Security::Encryption {
    namespace {
        constexpr int Nonce = 12;
        constexpr int Tag = 16;

        void Check(int result)
        {
            if (result != 1) throw std::runtime_error("OpenSSL operation failed");
        }

        auto Context()
        {
            std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(
                EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
            if (!ctx) throw std::bad_alloc();
            return ctx;
        }

        int Length(std::size_t size)
        {
            if (size > INT_MAX - EVP_MAX_BLOCK_LENGTH)
                throw std::length_error("Message too large");
            return static_cast<int>(size);
        }
    }

    Key GenerateKey()
    {
        Key key{};
        Check(RAND_bytes(key.data(), static_cast<int>(key.size())));
        return key;
    }

    std::string Encrypt(std::string_view plaintext, const Key& key)
    {
        const int length = Length(plaintext.size());
        auto ctx = Context();
        std::string output(Nonce + plaintext.size() + Tag + EVP_MAX_BLOCK_LENGTH, '\0');
        auto* bytes = reinterpret_cast<unsigned char*>(output.data());
        Check(RAND_bytes(bytes, Nonce));
        Check(EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key.data(), bytes));
        int written = 0, final = 0;
        if (length)
            Check(EVP_EncryptUpdate(ctx.get(), bytes + Nonce, &written,
                                    reinterpret_cast<const unsigned char*>(plaintext.data()), length));
        Check(EVP_EncryptFinal_ex(ctx.get(), bytes + Nonce + written, &final));
        const auto tagOffset = static_cast<std::size_t>(Nonce) + written + final;
        Check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, Tag, bytes + tagOffset));
        output.resize(tagOffset + Tag);
        return output;
    }

    std::string Decrypt(std::string_view message, const Key& key)
    {
        if (message.size() < Nonce + Tag) throw std::runtime_error("Incomplete message");
        const int length = Length(message.size() - Nonce - Tag);
        auto ctx = Context();
        const auto* bytes = reinterpret_cast<const unsigned char*>(message.data());
        std::string tag(message.substr(message.size() - Tag));
        Check(EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key.data(), bytes));
        Check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, Tag, tag.data()));

        std::string plaintext(length + EVP_MAX_BLOCK_LENGTH, '\0');
        auto* out = reinterpret_cast<unsigned char*>(plaintext.data());
        int written = 0, final = 0;
        if ((length && EVP_DecryptUpdate(ctx.get(), out, &written, bytes + Nonce, length) != 1) ||
            EVP_DecryptFinal_ex(ctx.get(), out + written, &final) != 1) {
            OPENSSL_cleanse(out, plaintext.size());
            throw std::runtime_error("Message authentication failed");
        }
        plaintext.resize(written + final);
        return plaintext;
    }
}
