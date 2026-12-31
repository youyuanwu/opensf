#pragma once

#include "utf16_types.h"
#include <expected>
#include <span>
#include <system_error>

namespace opensf::utf16
{
    bool is_valid(view input) noexcept;
    // Counts code units, without a terminator. On failure a valid prefix may have been written.
    std::expected<std::size_t, std::errc> decode(std::string_view input, std::span<code_unit> output) noexcept;
    std::expected<string, std::errc> from_utf8(std::string_view input);
    std::expected<std::string, std::errc> to_utf8(view input);
}
