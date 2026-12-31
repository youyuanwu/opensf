#include "../File.h"
#include <windows.h>
#include <shlwapi.h>

import std;

namespace opensf::os
{
    namespace fs = std::filesystem;

    file_timestamp to_system_time(fs::file_time_type time)
    {
        return std::chrono::clock_cast<std::chrono::system_clock>(time);
    }

    bool file_name_matches(fs::path const & name, fs::path const & pattern)
    {
        return ::PathMatchSpecW(name.c_str(), pattern.c_str()) != FALSE;
    }

    static std::error_code file_error() { return {static_cast<int>(::GetLastError()), std::system_category()}; }

    std::error_code flush_volume(wchar_t drive)
    {
        if (!drive) { return std::make_error_code(std::errc::invalid_argument); }
        wchar_t const path[] = {L'\\', L'\\', L'.', L'\\', drive, L':', L'\0'};
        auto volume = ::CreateFileW(path, FILE_GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        if (volume == INVALID_HANDLE_VALUE) { return file_error(); }
        auto error = ::FlushFileBuffers(volume) ? std::error_code{} : file_error();
        if (!::CloseHandle(volume) && !error) { return file_error(); }
        return error;
    }

    std::expected<file_metadata, std::error_code> metadata(fs::path const & path)
    {
        WIN32_FILE_ATTRIBUTE_DATA data{};
        if (!::GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) { return std::unexpected(file_error()); }
        auto timestamp = [](FILETIME time) {
            auto ticks = (static_cast<std::int64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
            using tick = std::chrono::duration<std::int64_t, std::ratio<1, 10000000>>;
            return file_timestamp(tick(ticks - 116444736000000000LL));
        };
        auto flags = data.dwFileAttributes;
        return file_metadata{
            flags & FILE_ATTRIBUTE_DIRECTORY ? fs::file_type::directory : fs::file_type::regular,
            (flags & FILE_ATTRIBUTE_REPARSE_POINT) != 0, (flags & FILE_ATTRIBUTE_READONLY) != 0,
            static_cast<std::uint32_t>(flags & ~(FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY)),
            (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow,
            timestamp(data.ftCreationTime), timestamp(data.ftLastAccessTime), timestamp(data.ftLastWriteTime)};
    }

    std::error_code set_file_attributes(fs::path const & path, bool read_only, std::uint32_t extra)
    {
        auto flags = extra | (read_only ? FILE_ATTRIBUTE_READONLY : 0);
        if (!::SetFileAttributesW(path.c_str(), flags ? flags : FILE_ATTRIBUTE_NORMAL)) { return file_error(); }
        return {};
    }

    std::error_code unlink_file(fs::path const & path, bool clear_read_only)
    {
        if (clear_read_only)
        {
            auto flags = ::GetFileAttributesW(path.c_str());
            if (flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_READONLY))
            {
                ::SetFileAttributesW(path.c_str(), flags & ~FILE_ATTRIBUTE_READONLY);
            }
        }
        if (!::DeleteFileW(path.c_str())) { return file_error(); }
        return {};
    }

    std::error_code rename_replace(fs::path const & source, fs::path const & destination)
    {
        auto flags = ::GetFileAttributesW(destination.c_str());
        bool read_only = flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_READONLY);
        if (read_only && !::SetFileAttributesW(destination.c_str(), flags & ~FILE_ATTRIBUTE_READONLY)) { return file_error(); }
        if (::MoveFileExW(source.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { return {}; }
        auto error = file_error();
        if (read_only) { ::SetFileAttributesW(destination.c_str(), flags); }
        return error;
    }

    std::error_code replace_file(fs::path const & original, fs::path const & replacement,
                                 fs::path const & backup, bool ignore_metadata_errors)
    {
        if (::ReplaceFileW(original.c_str(), replacement.c_str(), backup.empty() ? nullptr : backup.c_str(),
                           ignore_metadata_errors ? REPLACEFILE_IGNORE_MERGE_ERRORS : 0, nullptr, nullptr)) { return {}; }
        return file_error();
    }

    std::error_code rename_no_replace(std::filesystem::path const & source, std::filesystem::path const & destination)
    {
        if (::MoveFileExW(source.c_str(), destination.c_str(), MOVEFILE_WRITE_THROUGH)) { return {}; }
        return {static_cast<int>(::GetLastError()), std::system_category()};
    }

    std::error_code exchange_paths(std::filesystem::path const &, std::filesystem::path const &)
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }
}
