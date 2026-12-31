module;

#include <unicode/ustring.h>

module opensf.dns.text;
import std;

namespace opensf::dns
{
    static_assert(sizeof(wchar_t) == sizeof(UChar));

    std::optional<std::string> to_utf8(std::wstring_view text, std::size_t max_bytes)
    {
        if (text.size() > max_bytes || !std::in_range<std::int32_t>(max_bytes)) return std::nullopt;
        std::u16string input(text.begin(), text.end());
        std::string result((std::min)(max_bytes, 3 * text.size()), '\0');
        std::int32_t length = 0;
        UErrorCode error = U_ZERO_ERROR;
        u_strToUTF8(result.data(), static_cast<std::int32_t>(result.size()), &length,
            input.data(), static_cast<std::int32_t>(input.size()), &error);
        if (U_FAILURE(error)) return std::nullopt;
        result.resize(length);
        return result;
    }

    std::optional<std::wstring> from_utf8(std::string_view text)
    {
        if (!std::in_range<std::int32_t>(text.size())) return std::nullopt;
        std::u16string result(text.size(), u'\0');
        std::int32_t length = 0;
        UErrorCode error = U_ZERO_ERROR;
        u_strFromUTF8(result.data(), static_cast<std::int32_t>(result.size()), &length,
            text.data(), static_cast<std::int32_t>(text.size()), &error);
        if (U_FAILURE(error)) return std::nullopt;
        return std::wstring(result.begin(), result.begin() + length);
    }
}
