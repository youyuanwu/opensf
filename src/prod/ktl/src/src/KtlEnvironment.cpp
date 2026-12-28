#include <algorithm>
#include <stdexcept>
#include <ktl.h>

import opensf.os.environment;
import opensf.os.system;

namespace
{
    template<class Char>
    DWORD environment_string(Char const* source, Char* destination, DWORD capacity, bool expand)
    {
        if (!source) { return 0; }
        try
        {
            std::string input;
            if constexpr (std::is_same_v<Char, char>) { input = source; }
            else { input = Utf16To8(source); }

            auto result = expand ? opensf::os::expand_environment(input) : opensf::os::getenv(input);
            if (!result) { return 0; }
            auto copy = [&](auto const& text) -> DWORD
            {
                if (text.size() >= UINT32_MAX) { return 0; }
                auto size = static_cast<DWORD>(text.size());
                if (!destination || capacity <= size) { return size + 1; }
                std::copy_n(text.c_str(), size + 1, destination);
                return expand ? size + 1 : size;
            };
            if constexpr (std::is_same_v<Char, char>) { return copy(*result); }
            else { return copy(Utf8To16(*result)); }
        }
        catch (std::range_error const&) { return 0; }
        catch (std::bad_alloc const&) { return 0; }
    }
}

DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR buffer, DWORD capacity)
{
    return environment_string(name, buffer, capacity, false);
}

DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR buffer, DWORD capacity)
{
    return environment_string(name, buffer, capacity, false);
}

DWORD WINAPI ExpandEnvironmentStringsA(LPCSTR text, LPSTR buffer, DWORD capacity)
{
    return environment_string(text, buffer, capacity, true);
}

DWORD WINAPI ExpandEnvironmentStringsW(LPCWSTR text, LPWSTR buffer, DWORD capacity)
{
    return environment_string(text, buffer, capacity, true);
}

DWORD GetModuleFileNameW(HMODULE module, LPWSTR buffer, DWORD capacity)
{
    if (!buffer || !capacity) { return 0; }
    try
    {
        auto path = module ? opensf::os::module_path() : opensf::os::executable_path();
        if (!path) { return 0; }
        auto text = Utf8To16(path->native());
        auto length = (std::min)(text.size(), size_t(capacity - 1));
        std::copy_n(text.data(), length, buffer);
        buffer[length] = L'\0';
        if (length != text.size())
        {
            SetLastError(ERROR_INSUFFICIENT_BUFFER);
            return capacity;
        }
        return static_cast<DWORD>(length);
    }
    catch (std::range_error const&) { return 0; }
    catch (std::bad_alloc const&) { return 0; }
}
