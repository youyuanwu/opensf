#pragma once

#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

namespace opensf::utf16
{
    // SF literals and records share this type, not the host's wide-character ABI.
    using code_unit = wchar_t;
    static_assert(sizeof(code_unit) == 2, "SF UTF-16 requires -fshort-wchar");
    using string = std::basic_string<code_unit>;
    using view = std::basic_string_view<code_unit>;

    // Counts code units, without a terminator. On failure a valid prefix may have been written.
    std::expected<std::size_t, std::errc> decode(std::string_view input, std::span<code_unit> output) noexcept;
    std::expected<string, std::errc> from_utf8(std::string_view input);
    std::expected<std::string, std::errc> to_utf8(view input);
}
