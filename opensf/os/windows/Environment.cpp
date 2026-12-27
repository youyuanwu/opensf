module;

#include "Utf.h"

module opensf.os.environment;
import std;

namespace opensf::os
{
    std::error_code detail::write_variable(std::string const & name, std::string const * value)
    {
        auto key = windows::wide(name);
        if (!key) return key.error();
        auto text = windows::wide(value ? std::string_view(*value) : std::string_view{});
        if (!text) return text.error();
        if (!::SetEnvironmentVariableW(key->c_str(), value ? text->c_str() : nullptr))
        {
            auto error = windows::last_error();
            if (value || error.value() != ERROR_ENVVAR_NOT_FOUND) return error;
        }
        return {};
    }

    std::expected<std::string, std::error_code> detail::read_variable(std::string const & name)
    {
        auto key = windows::wide(name);
        if (!key) return std::unexpected(key.error());
        std::wstring value(256, L'\0');
        for (;;)
        {
            ::SetLastError(ERROR_SUCCESS);
            auto length = ::GetEnvironmentVariableW(key->c_str(), value.data(), static_cast<DWORD>(value.size()));
            if (!length)
            {
                auto error = windows::last_error();
                if (error.value() == ERROR_ENVVAR_NOT_FOUND)
                    return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
                if (error) return std::unexpected(error);
            }
            if (length < value.size()) return windows::utf8(std::wstring_view(value).substr(0, length));
            value.resize(length);
        }
    }

    std::expected<environment_map, std::error_code> detail::read_environment()
    {
        std::unique_ptr<wchar_t, decltype(&::FreeEnvironmentStringsW)> block(
            ::GetEnvironmentStringsW(), &::FreeEnvironmentStringsW);
        if (!block) return std::unexpected(windows::last_error());
        environment_map result;
        for (auto entry = block.get(); *entry; )
        {
            std::wstring_view line(entry);
            entry += line.size() + 1;
            if (line.starts_with(L'=')) continue;
            auto item = windows::utf8(line);
            if (!item) return std::unexpected(item.error());
            auto equal = item->find('=');
            if (equal != item->npos) result.emplace(item->substr(0, equal), item->substr(equal + 1));
        }
        return result;
    }

    char path_list_separator() noexcept { return ';'; }

    std::expected<std::string, std::error_code> expand_environment(std::string const & text)
    {
        auto input = windows::wide(text);
        if (!input) return std::unexpected(input.error());
        std::wstring value(256, L'\0');
        for (;;)
        {
            auto length = ::ExpandEnvironmentStringsW(input->c_str(), value.data(), static_cast<DWORD>(value.size()));
            if (!length) return std::unexpected(windows::last_error());
            if (length <= value.size()) return windows::utf8(std::wstring_view(value).substr(0, length - 1));
            value.resize(length);
        }
    }
}
