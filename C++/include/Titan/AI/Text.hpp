#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace Titan::AI::Text {
    // Split on whitespace and trim surrounding punctuation. Preserve case and inner hyphens.
    [[nodiscard]] std::vector<std::string> Tokenize(std::string_view text);
}
