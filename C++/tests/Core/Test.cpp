#include <Titan/Core/Core.hpp>
#include "../Check.hpp"

#include <array>
#include <limits>

int main()
{
    using namespace Titan::Core;
    constexpr std::array values{12, 17, 17};
    static_assert(Algorithm::IndexOf(values, 17) == 1);
    static_assert(!Algorithm::IndexOf(values, 6));
    CHECK(!Algorithm::IndexOf(std::array<int, 0>{}, 9));
    CHECK(Time::GetCurrentDateTime().size() == 19);
    CHECK(Time::GetCurrentTime().size() == 8);
    CHECK(Time::GetCurrentDate().size() == 10);
    CHECK(Random::Integer(9, 9) == 9);
    CHECK(Random::Decimal(1.5, 1.5) == 1.5);
    for (int i = 0; i < 1000; ++i) {
        const int value = Random::Integer(1, 100);
        CHECK(value >= 1 && value <= 100);
        const double d = Random::Decimal(-2, 3);
        CHECK(d >= -2 && d <= 3);
    }
    ExpectThrow<std::invalid_argument>([] { (void)Random::Integer(2, 1); });
    ExpectThrow<std::invalid_argument>([] { (void)Random::Decimal(0, std::numeric_limits<double>::infinity()); });
}
