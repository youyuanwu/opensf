#include "../File.h"
#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>

import std;

namespace opensf::os
{
    namespace fs = std::filesystem;

    bool supports_delete_sharing() noexcept { return true; }

    file_timestamp to_system_time(fs::file_time_type time)
    {
        return std::chrono::clock_cast<std::chrono::system_clock>(time);
    }

    fs::file_time_type to_file_time(file_timestamp time)
    {
        return std::chrono::clock_cast<std::chrono::file_clock>(time);
    }

    bool file_name_matches(fs::path const & name, fs::path const & pattern)
    {
        return ::PathMatchSpecW(name.c_str(), pattern.c_str()) != FALSE;
    }

    static std::error_code file_error() { return {static_cast<int>(::GetLastError()), std::system_category()}; }

    fs::path native_path(fs::path path, path_format format)
    {
        path.make_preferred();
        auto const & name = path.native();
        // Convert the NT DOS devices prefix to its Win32 extended path spelling.
        if (format == path_format::native && name.starts_with(L"\\??\\")) { return L"\\\\?\\" + name.substr(4); }
        if (!path.is_absolute() || !path.has_relative_path() || name.starts_with(L"\\\\?\\") || name.starts_with(L"\\\\.\\"))
        {
            return path;
        }
        for (auto const & part : path)
        {
            if (part == L".." || part == L".") { return path; }
        }
        auto normal = path.lexically_normal().native();
        if (normal.starts_with(L"\\\\")) { return L"\\\\?\\UNC\\" + normal.substr(2); }
        return L"\\\\?\\" + normal;
    }

    std::expected<fs::path, std::error_code> qualify_path(fs::path const & path)
    {
        wchar_t qualified[MAX_PATH + 1]{};
        if (!::PathSearchAndQualifyW(path.c_str(), qualified, std::size(qualified)))
        {
            auto error = file_error();
            return std::unexpected(error ? error : std::make_error_code(std::errc::invalid_argument));
        }
        return fs::path(qualified);
    }

    std::expected<fs::path, std::error_code> temporary_directory()
    {
        std::wstring buffer(MAX_PATH + 1, L'\0');
        auto size = ::GetTempPathW(static_cast<DWORD>(buffer.size()), buffer.data());
        if (!size) { return std::unexpected(file_error()); }
        if (size >= buffer.size()) { return std::unexpected(std::make_error_code(std::errc::filename_too_long)); }
        buffer.resize(size);
        return fs::path(std::move(buffer));
    }

    std::error_code create_directory(fs::path const & path, fs::perms)
    {
        std::error_code error;
        if (fs::create_directory(path, error)) { return {}; }
        return error ? error : std::make_error_code(std::errc::file_exists);
    }

    std::error_code remove_directory(fs::path const & path, bool recursive, bool clear_read_only)
    {
        if (::PathIsRootW(path.c_str())) { return std::make_error_code(std::errc::invalid_argument); }
        if (::RemoveDirectoryW(path.c_str())) { return {}; }
        auto error = file_error();
        if (!recursive || error.value() != ERROR_DIR_NOT_EMPTY) { return error; }
        auto directory = metadata(path);
        if (!directory) { return directory.error(); }
        if (directory->symlink) { return error; }
        for (fs::directory_iterator it(path, error); !error && it != fs::directory_iterator{}; it.increment(error))
        {
            auto child = metadata(it->path());
            if (!child) { return child.error(); }
            auto removed = child->type == fs::file_type::directory
                ? remove_directory(it->path(), !child->symlink, clear_read_only)
                : unlink_file(it->path(), clear_read_only);
            if (removed) { return removed; }
        }
        if (error) { return error; }
        if (!::RemoveDirectoryW(path.c_str())) { return file_error(); }
        return {};
    }

    std::error_code replace_directory(fs::path const & source, fs::path const & destination)
    {
        auto error = rename_no_replace(source, destination);
        if (error != std::errc::file_exists) { return error; }
        auto target = metadata(destination);
        if (!target || target->type != fs::file_type::directory || target->symlink) { return error; }
        if (fs::equivalent(source, destination, error)) { return {}; }
        if (error) { return error; }

        // Windows cannot exchange directories. Keep the old tree until the new one is in place.
        GUID id{};
        wchar_t name[40]{};
        if (FAILED(::CoCreateGuid(&id)) || !::StringFromGUID2(id, name, std::size(name)))
        {
            return std::make_error_code(std::errc::io_error);
        }
        auto backup = destination.parent_path() / name;
        if (auto saved = rename_no_replace(destination, backup)) { return saved; }
        if (auto moved = rename_no_replace(source, destination))
        {
            if (auto restored = rename_no_replace(backup, destination)) { return restored; }
            return moved;
        }
        return remove_directory(backup, true, false);
    }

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

    static file_timestamp timestamp(std::int64_t ticks)
    {
        using tick = std::chrono::duration<std::int64_t, std::ratio<1, 10000000>>;
        return file_timestamp(tick(ticks - 116444736000000000LL));
    }

    std::expected<file_storage_info, std::error_code> storage_info(fs::path const & path)
    {
        auto handle = ::CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (handle == INVALID_HANDLE_VALUE) { return std::unexpected(file_error()); }
        FILE_BASIC_INFO basic{};
        FILE_STANDARD_INFO standard{};
        auto ok = ::GetFileInformationByHandleEx(handle, FileBasicInfo, &basic, sizeof(basic)) &&
                  ::GetFileInformationByHandleEx(handle, FileStandardInfo, &standard, sizeof(standard));
        auto error = ok ? std::error_code{} : file_error();
        ::CloseHandle(handle);
        if (error) { return std::unexpected(error); }
        return file_storage_info{static_cast<std::uint64_t>(standard.EndOfFile.QuadPart),
            static_cast<std::uint64_t>(standard.AllocationSize.QuadPart), timestamp(basic.LastAccessTime.QuadPart),
            timestamp(basic.LastWriteTime.QuadPart), timestamp(basic.ChangeTime.QuadPart), standard.Directory != FALSE};
    }

    std::expected<file_metadata, std::error_code> metadata(fs::path const & path)
    {
        WIN32_FILE_ATTRIBUTE_DATA data{};
        if (!::GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) { return std::unexpected(file_error()); }
        auto from_filetime = [](FILETIME time) {
            auto ticks = (static_cast<std::int64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
            return timestamp(ticks);
        };
        auto flags = data.dwFileAttributes;
        return file_metadata{
            flags & FILE_ATTRIBUTE_DIRECTORY ? fs::file_type::directory : fs::file_type::regular,
            (flags & FILE_ATTRIBUTE_REPARSE_POINT) != 0, (flags & FILE_ATTRIBUTE_READONLY) != 0,
            static_cast<std::uint32_t>(flags & ~(FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY)),
            (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow,
            from_filetime(data.ftCreationTime), from_filetime(data.ftLastAccessTime), from_filetime(data.ftLastWriteTime)};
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
