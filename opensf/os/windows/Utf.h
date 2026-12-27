#pragma once

#include <windows.h>
#include <expected>
#include <string>
#include <string_view>
#include <system_error>

namespace opensf::os::windows
{
    inline std::error_code last_error()
    {
        return {static_cast<int>(::GetLastError()), std::system_category()};
    }

    inline std::expected<std::wstring, std::error_code> wide(std::string_view text)
    {
        if (text.empty()) return std::wstring{};
        std::wstring result(text.size(), L'\0');
        int length = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()));
        if (!length) return std::unexpected(last_error());
        result.resize(length);
        return result;
    }

    inline std::expected<std::string, std::error_code> utf8(std::wstring_view text)
    {
        if (text.empty()) return std::string{};
        std::string result(text.size() * 3, '\0');
        int length = ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()), nullptr, nullptr);
        if (!length) return std::unexpected(last_error());
        result.resize(length);
        return result;
    }
}
