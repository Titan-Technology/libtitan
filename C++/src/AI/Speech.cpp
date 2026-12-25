#include <Titan/AI/Speech.hpp>
#include <Titan/AI/Text.hpp>

#include <SFML/Audio.hpp>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>

namespace Titan::AI {
    class Speech::Impl {
    public:
        enum class State { idle, speaking, stopping };

        explicit Impl(std::filesystem::path path) : directory(std::move(path))
        {
            if (!std::filesystem::is_directory(directory))
                throw std::invalid_argument("Missing speech resource directory");
        }

        const std::filesystem::path directory;
        std::atomic<State> state{State::idle};
        std::atomic<float> volume{100.f};
    };

    Speech::Speech(std::filesystem::path directory)
        : implementation(std::make_unique<Impl>(std::move(directory))) {}
    Speech::~Speech() = default;
    Speech::Speech(Speech&&) noexcept = default;
    Speech& Speech::operator=(Speech&&) noexcept = default;

    void Speech::Stop() noexcept
    {
        auto expected = Impl::State::speaking;
        implementation->state.compare_exchange_strong(expected, Impl::State::stopping);
    }

    bool Speech::IsSpeaking() const noexcept
    {
        return implementation->state.load() != Impl::State::idle;
    }

    void Speech::SetVolume(float volume)
    {
        if (!(volume >= 0.f && volume <= 100.f))
            throw std::invalid_argument("Volume must be between 0 and 100");
        implementation->volume = volume;
    }

    std::vector<std::string> Speech::Speak(std::string_view text)
    {
        auto& impl = *implementation;
        auto expected = Impl::State::idle;
        if (!impl.state.compare_exchange_strong(expected, Impl::State::speaking))
            throw std::logic_error("Speech playback already in progress");
        struct Reset {
            Impl& impl;
            ~Reset() { impl.state = Impl::State::idle; }
        } reset{impl};

        std::vector<std::string> missing;
        sf::Music music;
        for (const auto& word : Text::Tokenize(text)) {
            if (impl.state != Impl::State::speaking) break;
            if (word.find_first_of("/\\:") != std::string::npos ||
                word.find('\0') != std::string::npos) {
                missing.push_back(word);
                continue;
            }
            const auto file = impl.directory / (word + ".ogg");
            if (!std::filesystem::is_regular_file(file) || !music.openFromFile(file.string())) {
                missing.push_back(word);
                continue;
            }
            music.setVolume(impl.volume.load());
            music.play();
            while (music.getStatus() == sf::Music::Playing) {
                if (impl.state == Impl::State::stopping) {
                    music.stop();
                    break;
                }
                music.setVolume(impl.volume.load());
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        return missing;
    }
}
