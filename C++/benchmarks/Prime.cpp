#include <Titan/Math/Prime.hpp>

#include <chrono>
#include <iostream>

int main()
{
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto count = Titan::Math::Prime::CountUpTo(99999);
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start);
    std::cout << count << " primes under 100,000 in " << elapsed.count() << " ms\n";
}
