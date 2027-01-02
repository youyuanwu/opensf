#pragma once

#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <variant>
#include "Common/TryParse.h"

namespace Common
{
    using JsonNumberInput = std::variant<double, std::wstring>;
    using JsonUInt32Input = std::optional<JsonNumberInput>;

    inline bool TryReadJsonNumber(JsonNumberInput const & input, double & value)
    {
        double number{};
        if (auto text = std::get_if<std::wstring>(&input))
        {
            if (!text->empty() && !TryParseDouble(*text, number)) { return false; }
        }
        else { number = std::get<double>(input); }
        if (!std::isfinite(number)) { return false; }
        value = number;
        return true;
    }

    // SF checks the range before truncation and keeps the destination
    // unchanged for missing or null fields.
    template<std::unsigned_integral T>
        requires (sizeof(T) <= sizeof(std::uint32_t))
    bool TryReadJsonUnsigned(JsonNumberInput const & input, T & value)
    {
        double number{};
        if (!TryReadJsonNumber(input, number) || number < 0 || number > (std::numeric_limits<T>::max)()) { return false; }
        value = static_cast<T>(number);
        return true;
    }

    inline bool TryReadJsonUInt32(JsonUInt32Input const & input, std::uint32_t & value)
    {
        return !input || TryReadJsonUnsigned(*input, value);
    }
}
