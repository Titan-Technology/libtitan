#include <Titan/Math/Math.hpp>
#include "../Check.hpp"

int main()
{
    using namespace Titan::Math::Prime;
    CHECK(!IsPrime(-5));
    CHECK(IsPrime(2));
    CHECK(!IsPrime(49));
    CHECK(IsPrime(2147483647));
    CHECK(CountUpTo(-1) == 0);
    CHECK(CountUpTo(2) == 1);
    CHECK(CountUpTo(99999) == 9592);
}
