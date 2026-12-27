module;

#if defined(_WIN32)
#include <windows.h>
#else
#include <cerrno>
#include <cstdlib>
#include <unistd.h>
#if defined(__APPLE__)
#include <crt_externs.h>
#endif
#endif

module opensf.os.environment;
import std;

namespace opensf::os
{
    namespace
    {
        // Copy values and snapshots while holding the same lock as mutations.
        std::mutex environment_lock;

        bool valid_name(std::string const & name)
        {
            return !name.empty() && !name.contains('=') && !name.contains('\0');
        }

#if defined(_WIN32)
        std::error_code last_error()
        {
            return {static_cast<int>(::GetLastError()), std::system_category()};
        }

        std::expected<std::wstring, std::error_code> wide(std::string const & text)
        {
            if (text.empty()) return std::wstring{};
            std::wstring result(text.size(), L'\0');
            int length = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()));
            if (!length) return std::unexpected(last_error());
            result.resize(length);
            return result;
        }

        std::expected<std::string, std::error_code> utf8(std::wstring_view text)
        {
            if (text.empty()) return std::string{};
            std::string result(text.size() * 3, '\0');
            int length = ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
                static_cast<int>(text.size()), result.data(), static_cast<int>(result.size()), nullptr, nullptr);
            if (!length) return std::unexpected(last_error());
            result.resize(length);
            return result;
        }
#endif

        std::error_code change(std::string const & name, std::string const * value)
        {
            if (!valid_name(name) || (value && value->contains('\0')))
                return std::make_error_code(std::errc::invalid_argument);
            std::lock_guard guard(environment_lock);
#if defined(_WIN32)
            auto key = wide(name);
            if (!key) return key.error();
            auto text = wide(value ? *value : std::string{});
            if (!text) return text.error();
            if (!::SetEnvironmentVariableW(key->c_str(), value ? text->c_str() : nullptr))
                return last_error();
#else
            int rc = value ? ::setenv(name.c_str(), value->c_str(), 1) : ::unsetenv(name.c_str());
            if (rc != 0) return {errno, std::generic_category()};
#endif
            return {};
        }
    }

    std::error_code setenv(std::string const & name, std::string const & value)
    {
        return change(name, &value);
    }

    std::error_code unsetenv(std::string const & name)
    {
        return change(name, nullptr);
    }

    std::expected<std::string, std::error_code> getenv(std::string const & name)
    {
        if (!valid_name(name)) return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        std::lock_guard guard(environment_lock);
#if defined(_WIN32)
        auto key = wide(name);
        if (!key) return std::unexpected(key.error());
        std::wstring value(256, L'\0');
        for (;;)
        {
            ::SetLastError(ERROR_SUCCESS);
            auto length = ::GetEnvironmentVariableW(key->c_str(), value.data(), static_cast<DWORD>(value.size()));
            if (!length && ::GetLastError() != ERROR_SUCCESS)
            {
                if (::GetLastError() == ERROR_ENVVAR_NOT_FOUND) break;
                return std::unexpected(last_error());
            }
            if (length < value.size()) return utf8(std::wstring_view(value).substr(0, length));
            value.resize(length);
        }
#else
        if (auto value = std::getenv(name.c_str())) return std::string(value);
#endif
        return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
    }

    std::expected<environment_map, std::error_code> environment()
    {
        std::lock_guard guard(environment_lock);
        environment_map result;
#if defined(_WIN32)
        std::unique_ptr<wchar_t, decltype(&::FreeEnvironmentStringsW)> block(
            ::GetEnvironmentStringsW(), &::FreeEnvironmentStringsW);
        if (!block) return std::unexpected(last_error());
        for (auto entry = block.get(); *entry; )
        {
            std::wstring_view line(entry);
            entry += line.size() + 1;
            auto converted = utf8(line);
            if (!converted) return std::unexpected(converted.error());
            std::string_view item(*converted);
#else
#if defined(__APPLE__)
        auto entries = *_NSGetEnviron();
#else
        auto entries = ::environ;
#endif
        for (auto entry = entries; entry && *entry; ++entry)
        {
            std::string_view item(*entry);
#endif
            auto equal = item.find('=');
            if (equal != 0 && equal != item.npos)
                result.emplace(item.substr(0, equal), item.substr(equal + 1));
        }
        return result;
    }
}
