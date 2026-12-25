#include <Titan/AI/AI.hpp>
#include "../Check.hpp"

int main()
{
    using Titan::AI::Text::Tokenize;
    CHECK(Tokenize("   \t... \n").empty());
    const auto words = Tokenize("  Good,   morning!\nIt's   high-tech. ");
    CHECK(words.size() == 4);
    CHECK(words[0] == "Good" && words[1] == "morning");
    CHECK(words[2] == "It's" && words[3] == "high-tech");
    std::string text;
    for (int i = 0; i < 500; ++i) text += "example ";
    CHECK(Tokenize(text).size() == 500);
    CHECK(Tokenize(std::string(4096, 'a')).at(0).size() == 4096);
}
