module;
#include <opensf/utf16.h>

module opensf.ktl.utf;
import std;

std::optional<std::size_t> ktl::utf::decode(std::string_view input, std::span<wchar_t> output) noexcept
{
    auto written = opensf::utf16::decode(input, output);
    if (!written) { return std::nullopt; }
    return *written;
}

std::wstring Utf8To16(std::string_view input)
{
    auto result = opensf::utf16::from_utf8(input);
    if (!result) { throw std::range_error("Invalid UTF-8"); }
    return std::move(*result);
}

std::string Utf16To8(std::wstring_view input)
{
    auto result = opensf::utf16::to_utf8(input);
    if (!result)
    {
        if (result.error() == std::errc::value_too_large) { throw std::length_error("UTF-16 input too long"); }
        throw std::range_error("Invalid UTF-16");
    }
    return std::move(*result);
}
