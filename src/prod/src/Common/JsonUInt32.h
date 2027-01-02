#pragma once

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <variant>
#include "Common/TryParse.h"

namespace Common
{
    using JsonUInt32Input = std::optional<std::variant<double, std::wstring>>;

    // SF accepts quoted numbers, checks the range before truncation and keeps
    // the destination unchanged for missing or null fields.
    inline bool TryReadJsonUInt32(JsonUInt32Input const & input, std::uint32_t & value)
    {
        if (!input) { return true; }
        double number{};
        if (auto text = std::get_if<std::wstring>(&*input))
        {
            if (!text->empty() && !TryParseDouble(*text, number)) { return false; }
        }
        else { number = std::get<double>(*input); }
        if (!(number >= 0 && number <= (std::numeric_limits<std::uint32_t>::max)())) { return false; }
        value = static_cast<std::uint32_t>(number);
        return true;
    }
}
