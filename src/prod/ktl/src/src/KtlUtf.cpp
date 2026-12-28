#include "KtlUtf.h"
#include <stdexcept>
#include <unicode/utf8.h>
#include <unicode/utf16.h>

static_assert(sizeof(wchar_t) == 2);

// ICU's code-unit macros work directly on short wchar_t without aliasing it as char16_t.
std::optional<size_t> ktl::utf::decode(std::string_view input, std::span<wchar_t> output) noexcept
{
    size_t written = 0;
    for (size_t i = 0; i < input.size();)
    {
        UChar32 codepoint;
        U8_NEXT(input.data(), i, input.size(), codepoint);
        if (codepoint < 0 || written == output.size()) { return std::nullopt; }
        bool error = false;
        U16_APPEND(output.data(), written, output.size(), codepoint, error);
        if (error) { return std::nullopt; }
    }
    return written;
}

std::wstring Utf8To16(std::string_view input)
{
    std::wstring result(input.size(), L'\0');
    auto written = ktl::utf::decode(input, result);
    if (!written) { throw std::range_error("Invalid UTF-8"); }
    result.resize(*written);
    return result;
}

std::string Utf16To8(std::wstring_view input)
{
    std::string result;
    if (input.size() > result.max_size() / 3) { throw std::length_error("UTF-16 input too long"); }
    result.resize(3 * input.size());
    size_t written = 0;
    for (size_t i = 0; i < input.size();)
    {
        UChar32 codepoint;
        U16_NEXT(input.data(), i, input.size(), codepoint);
        bool error = false;
        U8_APPEND(result.data(), written, result.size(), codepoint, error);
        if (error) { throw std::range_error("Invalid UTF-16"); }
    }
    result.resize(written);
    return result;
}
