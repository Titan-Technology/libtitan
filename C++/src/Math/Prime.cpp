#include <Titan/Math/Prime.hpp>

#include <cstdint>

namespace Titan::Math::Prime {
    bool IsPrime(int value) noexcept
    {
        if (value < 2) return false;
        if (value % 2 == 0) return value == 2;
        for (int d = 3; d <= value / d; d += 2)
            if (value % d == 0) return false;
        return true;
    }

    int CountUpTo(int inclusiveLimit) noexcept
    {
        if (inclusiveLimit < 2) return 0;
        int count = 1;
        for (std::int64_t n = 3; n <= inclusiveLimit; n += 2)
            if (IsPrime(static_cast<int>(n))) ++count;
        return count;
    }
}
