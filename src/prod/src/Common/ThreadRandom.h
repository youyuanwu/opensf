#pragma once

#include <cstdint>
#include <random>

// For non-security-sensitive choices and jitter. Keep Common::Random for seed replay.
namespace Common::ThreadRandom
{
    std::mt19937 & Engine();
    std::uint64_t NextBelow(std::uint64_t exclusiveMax);
    double NextDouble();

    template<class T>
    T Next(T exclusiveMax)
    {
        // Some selection loops also call Next when the collection is empty.
        if (exclusiveMax <= 1) return 0;
        return static_cast<T>(NextBelow(exclusiveMax));
    }
}
