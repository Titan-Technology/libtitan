#include <Titan/Interop/Python.hpp>

#include <array>
#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace Titan::Interop::Python {
    namespace {
        std::string Tuple(std::string_view text)
        {
            std::array<unsigned, 4> fields{};
            for (auto& field : fields) {
                const auto dot = text.find('.');
                const auto part = text.substr(0, dot);
                if (part.empty()) throw std::invalid_argument("Empty version field");
                const auto end = part.data() + part.size();
                const auto result = std::from_chars(part.data(), end, field);
                if (result.ec != std::errc{} || result.ptr != end || field > 65535)
                    throw std::invalid_argument("Expected a version field from 0 to 65535");
                if (dot == text.npos) {
                    return "(" + std::to_string(fields[0]) + ", " + std::to_string(fields[1]) +
                           ", " + std::to_string(fields[2]) + ", " + std::to_string(fields[3]) + ")";
                }
                text.remove_prefix(dot + 1);
            }
            throw std::invalid_argument("Too many version fields");
        }

        std::string Quote(std::string_view text)
        {
            std::string value = "u'";
            for (unsigned char ch : text) {
                if (ch == '\0') throw std::invalid_argument("NUL in metadata");
                if (ch < 32) {
                    constexpr char hex[] = "0123456789abcdef";
                    value += "\\x";
                    value += hex[ch >> 4];
                    value += hex[ch & 15];
                } else {
                    if (ch == '\\' || ch == '\'') value += '\\';
                    value += static_cast<char>(ch);
                }
            }
            return value + "'";
        }
    }

    void GenerateVersionFile(const VersionInfo& info, const std::filesystem::path& output)
    {
        std::ostringstream data;
        data << "VSVersionInfo(\n  ffi=FixedFileInfo(filevers=" << Tuple(info.fileVersion)
             << ", prodvers=" << Tuple(info.productVersion)
             << ", mask=0x3f, flags=0, OS=0x4, fileType=1, subtype=0, date=(0, 0)),\n"
                "  kids=[StringFileInfo([StringTable(u'040904b0', [\n";
        const auto field = [&](const char* key, const std::string& value) {
            data << "    StringStruct(u'" << key << "', " << Quote(value) << "),\n";
        };
        field("CompanyName", info.companyName);
        field("ProductName", info.productName);
        field("ProductVersion", info.productVersion);
        field("InternalName", info.internalName);
        field("OriginalFilename", info.originalFilename);
        field("FileVersion", info.fileVersion);
        field("FileDescription", info.fileDescription);
        field("LegalCopyright", info.legalCopyright);
        field("LegalTrademarks", info.legalTrademarks);
        data << "  ])]), VarFileInfo([VarStruct(u'Translation', [1033, 1200])])])\n";

        std::ofstream file;
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(output, std::ios::binary);
        file << data.str();
        file.close();
    }
}
