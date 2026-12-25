#include <Titan/AI/Text.hpp>

#include <cctype>
#include <sstream>

namespace Titan::AI::Text {
    std::vector<std::string> Tokenize(std::string_view text)
    {
        std::istringstream input{std::string(text)};
        std::vector<std::string> words;
        std::string token;
        while (input >> token) {
            auto word = std::string_view(token);
            while (!word.empty() && std::ispunct(static_cast<unsigned char>(word.front())))
                word.remove_prefix(1);
            while (!word.empty() && std::ispunct(static_cast<unsigned char>(word.back())))
                word.remove_suffix(1);
            if (!word.empty()) words.emplace_back(word);
        }
        return words;
    }
}
