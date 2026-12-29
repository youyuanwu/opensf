#pragma once

#include <utility>

// Define the operators in the enum's namespace so ADL also finds them in module consumers.
#define DECLARE_ENUM_FLAGS(T) \
    constexpr T operator|(T a, T b) { return static_cast<T>(std::to_underlying(a) | std::to_underlying(b)); } \
    constexpr T operator&(T a, T b) { return static_cast<T>(std::to_underlying(a) & std::to_underlying(b)); } \
    constexpr T operator^(T a, T b) { return static_cast<T>(std::to_underlying(a) ^ std::to_underlying(b)); } \
    constexpr T operator~(T a) { return static_cast<T>(~std::to_underlying(a)); } \
    constexpr T & operator|=(T & a, T b) { return a = a | b; } \
    constexpr T & operator&=(T & a, T b) { return a = a & b; } \
    constexpr T & operator^=(T & a, T b) { return a = a ^ b; }
