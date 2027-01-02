module;

#include <opensf/utf16_types.h>

export module opensf.ktl.utf;
import std;

export namespace opensf::utf16
{
    using ::opensf::utf16::code_unit;
    using ::opensf::utf16::counted_string;
    using ::opensf::utf16::max_counted_units;
    using ::opensf::utf16::as_view;
}

export namespace ktl::utf
{
    std::optional<std::size_t> decode(std::string_view input, std::span<wchar_t> output) noexcept;
}

export std::wstring Utf8To16(std::string_view input);
export std::string Utf16To8(std::wstring_view input);

export inline std::wstring Utf8To16(char const* input) { return Utf8To16(std::string_view(input)); }
export inline std::string Utf16To8(wchar_t const* input) { return Utf16To8(std::wstring_view(input)); }
