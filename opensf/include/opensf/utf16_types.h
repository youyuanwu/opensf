#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

// Keep the original tag for the C++ ABI of KTL's counted-string overloads.
struct _UNICODE_STRING
{
    std::uint16_t Length;
    std::uint16_t MaximumLength;
    wchar_t* Buffer;
};

namespace opensf::utf16
{
    // SF literals and records share this type, not the host's wide-character ABI.
    using code_unit = wchar_t;
    static_assert(sizeof(code_unit) == 2, "SF UTF-16 requires -fshort-wchar");
    using string = std::basic_string<code_unit>;
    using view = std::basic_string_view<code_unit>;

    using counted_string = ::_UNICODE_STRING;
    inline constexpr std::size_t max_counted_units = UINT16_MAX / sizeof(code_unit);

    constexpr view as_view(const counted_string& text) noexcept
    {
        return text.Length ? view(text.Buffer, text.Length / sizeof(code_unit)) : view{};
    }
}
