#pragma once

#include <charconv>
#include <string_view>

namespace opensf::compat
{
    // Unlike SF's strict integer parser, the CRT accepts a decimal prefix.
    inline int decimal_prefix(std::string_view text) noexcept
    {
        auto first = text.find_first_not_of(" \t\n\r\f\v");
        if (first == text.npos) return 0;
        text.remove_prefix(first);
        if (text.starts_with('+'))
        {
            text.remove_prefix(1);
            if (text.starts_with('-')) return 0;
        }

        int value = 0;
        std::from_chars(text.data(), text.data() + text.size(), value);
        return value;
    }
}
