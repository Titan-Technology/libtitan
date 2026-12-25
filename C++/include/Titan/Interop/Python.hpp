#pragma once

#include <filesystem>
#include <string>

namespace Titan::Interop::Python {
    struct VersionInfo {
        std::string companyName;
        std::string productName;
        std::string productVersion;
        std::string internalName;
        std::string originalFilename;
        std::string fileVersion;
        std::string fileDescription;
        std::string legalCopyright;
        std::string legalTrademarks;
    };

    // PyInstaller version resource. Supply one to four decimal fields for both versions.
    void GenerateVersionFile(const VersionInfo& info, const std::filesystem::path& output);
}
