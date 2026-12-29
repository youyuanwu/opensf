#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string_view>

namespace Common
{
    inline std::optional<std::wstring_view> BoundedString(wchar_t const * text, std::size_t capacity) noexcept
    {
        if (!text) return std::nullopt;
        for (std::size_t i = 0; i < capacity; ++i)
        {
            if (text[i] == L'\0') return std::wstring_view(text, i);
        }
        return std::nullopt;
    }

    // Fixed SF records keep a terminated prefix even when the value is too long.
    template<std::size_t N>
    bool CopyToFixedBuffer(wchar_t (&destination)[N], wchar_t const * text) noexcept
    {
        if (!text) return false;
        auto value = BoundedString(text, N);
        auto length = value ? value->size() : N - 1;
        std::copy_n(text, length, destination);
        destination[length] = L'\0';
        return value.has_value();
    }
}
