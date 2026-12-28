#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace ktl::utf
{
    std::optional<size_t> decode(std::string_view input, std::span<wchar_t> output) noexcept;
}

std::wstring Utf8To16(std::string_view input);
std::string Utf16To8(std::wstring_view input);

inline std::wstring Utf8To16(char const* input) { return Utf8To16(std::string_view(input)); }
inline std::string Utf16To8(wchar_t const* input) { return Utf16To8(std::wstring_view(input)); }
