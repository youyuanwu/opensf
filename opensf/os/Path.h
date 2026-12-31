#pragma once

#include <filesystem>
#include <string_view>

namespace opensf::os
{
    // Locate components without normalizing the spelling or allocating a path.
    struct path_syntax
    {
        wchar_t separator;

        constexpr bool is_separator(wchar_t c) const noexcept
        {
            return c == L'/' || c == separator;
        }

        // Index code units directly: SF's short wchar_t cannot use the host's wmemchr.
        constexpr std::size_t next_separator(std::wstring_view path, std::size_t start) const noexcept
        {
            for (auto i = start; i < path.size(); ++i)
            {
                if (is_separator(path[i])) { return i; }
            }
            return path.npos;
        }

        constexpr std::size_t volume_length(std::wstring_view path) const noexcept
        {
            if (separator != L'\\') { return 0; }
            auto at_separator = [&](std::size_t i) { return i < path.size() && is_separator(path[i]); };
            auto component_end = [&](std::size_t start) {
                auto end = next_separator(path, start);
                return end == path.npos ? path.size() : end;
            };
            std::size_t start = 0;
            if (at_separator(0) && at_separator(3) &&
                ((at_separator(1) && (path[2] == L'?' || path[2] == L'.')) || (path[1] == L'?' && path[2] == L'?')))
            {
                // Extended drive, volume GUID or UNC path.
                if (!at_separator(7) || (path[4] != L'U' && path[4] != L'u') ||
                    (path[5] != L'N' && path[5] != L'n') || (path[6] != L'C' && path[6] != L'c'))
                {
                    return component_end(4);
                }
                start = 8;
            }
            else if (at_separator(0) && at_separator(1)) { start = 2; }
            else { return at_separator(2) && path[1] == L':' ? 2 : 0; }

            // Both the server and share belong to the UNC volume.
            auto server_end = component_end(start);
            return server_end == path.size() ? server_end : component_end(server_end + 1);
        }

        constexpr std::size_t first_separator(std::wstring_view path) const noexcept
        {
            return next_separator(path, volume_length(path));
        }

        constexpr std::size_t last_separator(std::wstring_view path) const noexcept
        {
            auto volume = volume_length(path);
            for (auto i = path.size(); i > volume; --i)
            {
                if (is_separator(path[i - 1])) { return i - 1; }
            }
            return path.npos;
        }
    };

    inline constexpr path_syntax native_path_syntax{std::filesystem::path::preferred_separator};
}
