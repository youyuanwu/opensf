#include "../File.h"
#include <cerrno>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

import std;

namespace opensf::os
{
    namespace fs = std::filesystem;

    std::error_code flush_volume(wchar_t)
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }

    file_timestamp to_system_time(fs::file_time_type time)
    {
        return std::chrono::file_clock::to_sys(time);
    }

    bool file_name_matches(fs::path const & name, fs::path const & pattern)
    {
        std::string_view text = name.native(), glob = pattern.native();
        std::size_t i = 0, j = 0, star = glob.npos, retry = 0;
        while (i < text.size())
        {
            if (j < glob.size() && glob[j] == '*') { star = j++; retry = i; }
            else if (j < glob.size() && (glob[j] == '?' || glob[j] == text[i])) { ++i; ++j; }
            else if (star != glob.npos) { j = star + 1; i = ++retry; }
            else { return false; }
        }
        return glob.find_first_not_of('*', j) == glob.npos;
    }

    std::expected<file_metadata, std::error_code> metadata(fs::path const & path)
    {
        struct stat info;
        if (::stat(path.c_str(), &info) != 0) { return std::unexpected(std::error_code(errno, std::generic_category())); }
        std::error_code error;
        auto symlink = fs::is_symlink(path, error);
        if (error) { return std::unexpected(error); }
        auto timestamp = [](timespec time) {
            return file_timestamp(std::chrono::seconds(time.tv_sec)) + std::chrono::nanoseconds(time.tv_nsec);
        };
        auto type = S_ISDIR(info.st_mode) ? fs::file_type::directory :
            S_ISREG(info.st_mode) ? fs::file_type::regular : fs::file_type::unknown;
        bool read_only = (info.st_mode & (S_IRUSR | S_IWUSR)) == S_IRUSR;
        return file_metadata{type, symlink, read_only, 0, static_cast<std::uint64_t>(info.st_size),
#if defined(__APPLE__)
            timestamp(info.st_birthtimespec), timestamp(info.st_atimespec), timestamp(info.st_mtimespec)};
#else
            timestamp(info.st_ctim), timestamp(info.st_atim), timestamp(info.st_mtim)};
#endif
    }

    std::error_code set_file_attributes(fs::path const & path, bool read_only, std::uint32_t)
    {
        std::error_code error;
        auto status = fs::status(path, error);
        if (error) { return error; }
        if (!fs::is_regular_file(status) && !fs::is_directory(status)) { return std::make_error_code(std::errc::permission_denied); }
        auto permissions = status.permissions();
        if (read_only) { permissions &= ~(fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write); }
        else if ((permissions & fs::perms::owner_read) != fs::perms::none) { permissions |= fs::perms::owner_write; }
        if (permissions != status.permissions()) { fs::permissions(path, permissions, error); }
        return error;
    }

    std::error_code unlink_file(fs::path const & path, bool)
    {
        // Unlike filesystem::remove, unlink cannot delete an empty directory.
        if (::unlink(path.c_str()) == 0) { return {}; }
        return {errno, std::generic_category()};
    }

    std::error_code rename_replace(fs::path const & source, fs::path const & destination)
    {
        std::error_code error;
        fs::rename(source, destination, error);
        return error;
    }

    std::error_code replace_file(fs::path const & original, fs::path const & replacement, fs::path const & backup, bool)
    {
        if (original == replacement || backup == replacement || backup == original)
        {
            return std::make_error_code(std::errc::invalid_argument);
        }
        if (auto error = exchange_paths(original, replacement)) { return error; }
        auto error = backup.empty() ? unlink_file(replacement, false) : rename_replace(replacement, backup);
        if (error) { exchange_paths(original, replacement); }
        return error;
    }

    // LLFIO relink(false) can fall back to link/unlink. Publication must be atomic.
    std::error_code rename_no_replace(std::filesystem::path const & source, std::filesystem::path const & destination)
    {
#if defined(__APPLE__)
        if (::renamex_np(source.c_str(), destination.c_str(), RENAME_EXCL) == 0) { return {}; }
#else
        if (::renameat2(AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(), RENAME_NOREPLACE) == 0) { return {}; }
#endif
        return {errno, std::generic_category()};
    }

    std::error_code exchange_paths(std::filesystem::path const & first, std::filesystem::path const & second)
    {
#if defined(__APPLE__)
        if (::renamex_np(first.c_str(), second.c_str(), RENAME_SWAP) == 0) { return {}; }
#else
        if (::renameat2(AT_FDCWD, first.c_str(), AT_FDCWD, second.c_str(), RENAME_EXCHANGE) == 0) { return {}; }
#endif
        return {errno, std::generic_category()};
    }
}
