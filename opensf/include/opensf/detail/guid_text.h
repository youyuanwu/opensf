#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <string_view>

namespace opensf::guid_text
{
    enum class layout { compact, dashed, braced };

    template<class T>
    concept guid_record = requires (T record)
    {
        requires sizeof(record.Data1) == 4 && sizeof(record.Data2) == 2 && sizeof(record.Data3) == 2;
        requires sizeof(record.Data4) == 8 && sizeof(record.Data4[0]) == 1;
    };

    // Use the numeric fields, not the host byte order of the 16-byte record.
    template<layout Layout = layout::dashed, guid_record Guid>
    auto format(Guid const& value) noexcept
    {
        constexpr std::size_t size = Layout == layout::compact ? 32 : Layout == layout::dashed ? 36 : 38;
        std::array<char, size> text;
        auto out = text.data();
        auto hex = [&](auto field)
        {
            char digits[sizeof(field) * 2];
            auto end = digits + sizeof(digits);
            auto result = std::to_chars(digits, end, field, 16);
            out = std::fill_n(out, end - result.ptr, '0');
            out = std::copy(digits, result.ptr, out);
        };
        auto dash = [&] { if constexpr (Layout != layout::compact) { *out++ = '-'; } };

        if constexpr (Layout == layout::braced) { *out++ = '{'; }
        hex(value.Data1);
        dash();
        hex(value.Data2);
        dash();
        hex(value.Data3);
        dash();
        hex(value.Data4[0]);
        hex(value.Data4[1]);
        dash();
        for (std::size_t i = 2; i < 8; ++i) { hex(value.Data4[i]); }
        if constexpr (Layout == layout::braced) { *out = '}'; }
        return text;
    }

    template<class Char, guid_record Guid>
    bool parse(std::basic_string_view<Char> text, Guid& value) noexcept
    {
        if (text.size() != 36 || text[8] != '-' || text[13] != '-' || text[18] != '-' || text[23] != '-')
        {
            return false;
        }
        char ascii[36];
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            if (static_cast<unsigned>(text[i]) > 0x7f) { return false; }
            ascii[i] = static_cast<char>(text[i]);
        }
        auto hex = [&](std::size_t offset, auto& field)
        {
            auto first = ascii + offset;
            auto last = first + sizeof(field) * 2;
            auto result = std::from_chars(first, last, field, 16);
            return result.ec == std::errc{} && result.ptr == last;
        };

        Guid parsed{};
        if (!hex(0, parsed.Data1) || !hex(9, parsed.Data2) || !hex(14, parsed.Data3) ||
            !hex(19, parsed.Data4[0]) || !hex(21, parsed.Data4[1]))
        {
            return false;
        }
        for (std::size_t i = 2; i < 8; ++i)
        {
            if (!hex(24 + (i - 2) * 2, parsed.Data4[i])) { return false; }
        }
        value = parsed;
        return true;
    }
}
