#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Titan::AI {
    class Speech {
    public:
        explicit Speech(std::filesystem::path resourceDirectory);
        ~Speech();
        Speech(const Speech&) = delete;
        Speech& operator=(const Speech&) = delete;
        Speech(Speech&&) noexcept;
        Speech& operator=(Speech&&) noexcept;

        // Blocks until playback ends or Stop is requested. Returns missing words.
        std::vector<std::string> Speak(std::string_view text);
        void Stop() noexcept;
        [[nodiscard]] bool IsSpeaking() const noexcept;
        void SetVolume(float volume);

    private:
        class Impl;
        std::unique_ptr<Impl> implementation;
    };
}
