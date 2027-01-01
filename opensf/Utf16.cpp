#include <opensf/utf16.h>
#if __has_include(<icu.h>)
#include <icu.h>
#else
#include <unicode/utf8.h>
#include <unicode/utf16.h>
#endif

import std;

namespace opensf::utf16
{
    bool is_valid(view input) noexcept
    {
        for (std::size_t i = 0; i < input.size();)
        {
            UChar32 codepoint;
            U16_NEXT(input.data(), i, input.size(), codepoint);
            if (U_IS_SURROGATE(codepoint)) { return false; }
        }
        return true;
    }

    std::expected<std::size_t, std::errc> decode(std::string_view input, std::span<code_unit> output) noexcept
    {
        std::size_t written = 0;
        for (std::size_t i = 0; i < input.size();)
        {
            UChar32 codepoint;
            U8_NEXT(input.data(), i, input.size(), codepoint);
            if (codepoint < 0) { return std::unexpected(std::errc::illegal_byte_sequence); }
            if (output.size() - written < U16_LENGTH(codepoint))
            {
                return std::unexpected(std::errc::no_buffer_space);
            }
            U16_APPEND_UNSAFE(output.data(), written, codepoint);
        }
        return written;
    }

    std::expected<string, std::errc> from_utf8(std::string_view input)
    {
        string result(input.size(), L'\0');
        auto written = decode(input, result);
        if (!written) { return std::unexpected(written.error()); }
        result.resize(*written);
        return result;
    }

    std::expected<std::string, std::errc> to_utf8(view input)
    {
        std::string result;
        if (input.size() > result.max_size() / 3) { return std::unexpected(std::errc::value_too_large); }
        result.resize(3 * input.size());
        std::size_t written = 0;
        for (std::size_t i = 0; i < input.size();)
        {
            UChar32 codepoint;
            U16_NEXT(input.data(), i, input.size(), codepoint);
            bool error = false;
            U8_APPEND(result.data(), written, result.size(), codepoint, error);
            if (error) { return std::unexpected(std::errc::illegal_byte_sequence); }
        }
        result.resize(written);
        return result;
    }
}
