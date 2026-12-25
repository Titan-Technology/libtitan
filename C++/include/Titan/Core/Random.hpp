#pragma once

namespace Titan::Core::Random {
    // General-purpose sampling. Both integer bounds are inclusive.
    [[nodiscard]] int Integer(int minimum, int maximum);
    [[nodiscard]] double Decimal(double minimum, double maximum);
    [[nodiscard]] bool Boolean();
}
