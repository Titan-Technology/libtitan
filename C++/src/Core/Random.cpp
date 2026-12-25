#include <Titan/Core/Random.hpp>

#include <cmath>
#include <random>
#include <stdexcept>

namespace Titan::Core::Random {
    namespace {
        std::mt19937& Generator()
        {
            thread_local std::mt19937 engine{std::random_device{}()};
            return engine;
        }
    }

    int Integer(int minimum, int maximum)
    {
        if (minimum > maximum) throw std::invalid_argument("Reversed integer bounds");
        return std::uniform_int_distribution<int>(minimum, maximum)(Generator());
    }

    double Decimal(double minimum, double maximum)
    {
        if (minimum > maximum || !std::isfinite(maximum - minimum))
            throw std::invalid_argument("Invalid decimal bounds");
        if (minimum == maximum) return minimum;
        return std::uniform_real_distribution<double>(minimum, maximum)(Generator());
    }

    bool Boolean()
    {
        return std::bernoulli_distribution(0.5)(Generator());
    }
}
