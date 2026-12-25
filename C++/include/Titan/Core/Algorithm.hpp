#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>

namespace Titan::Core::Algorithm {
    // Return the first matching index, or no value if the range has no match.
    template<std::ranges::forward_range R, class T>
    [[nodiscard]] constexpr std::optional<std::size_t> IndexOf(const R& items, const T& value)
    {
        const auto match = std::ranges::find(items, value);
        if (match == std::ranges::end(items)) return std::nullopt;
        return static_cast<std::size_t>(std::ranges::distance(std::ranges::begin(items), match));
    }
}
