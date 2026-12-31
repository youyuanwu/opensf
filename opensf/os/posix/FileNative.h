#pragma once

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace opensf::os::native_file
{
    using handle = LLFIO_V2_NAMESPACE::native_handle_type;

    inline std::intptr_t value(handle h) { return h.fd; }
    inline handle attach(std::intptr_t fd, handle::disposition flags) { return {flags, static_cast<int>(fd)}; }

    inline std::error_code position(handle h, std::uint64_t & offset, bool set)
    {
        auto result = ::lseek(h.fd, set ? static_cast<off_t>(offset) : 0, set ? SEEK_SET : SEEK_CUR);
        if (result < 0) { return {errno, std::generic_category()}; }
        offset = result;
        return {};
    }

    inline std::error_code lock_error() { return {errno, std::generic_category()}; }

    inline std::expected<std::intptr_t, std::error_code> duplicate(std::intptr_t fd)
    {
        int copy;
        do { copy = ::fcntl(static_cast<int>(fd), F_DUPFD_CLOEXEC, 3); } while (copy < 0 && errno == EINTR);
        if (copy < 0) { return std::unexpected(std::error_code(errno, std::generic_category())); }
        return copy;
    }

    // An empty file asks the shared implementation to use LLFIO's normal open.
    inline std::expected<file, std::error_code> open_special(
        std::filesystem::path const & path, file_options & options, bool & truncate)
    {
        if (options.share != file_share::unspecified && options.lock == file_lock::none)
        {
            options.lock = options.share == file_share::none ? file_lock::exclusive : file_lock::shared;
        }
        bool create = options.creation == file_creation::create_new ||
                      options.creation == file_creation::create_always ||
                      options.creation == file_creation::open_or_create;
        bool atomic_truncate = truncate && options.direct_io && options.lock == file_lock::none;
        if (!atomic_truncate && options.access != file_access::write && (!create || options.permissions == std::filesystem::perms::unknown))
        {
            return file{};
        }

        // LLFIO's write mode is O_RDWR and creation always requests 0660.
        int flags = O_CLOEXEC;
        switch (options.access)
        {
        case file_access::read: flags |= O_RDONLY; break;
        case file_access::write: flags |= O_WRONLY; break;
        case file_access::read_write: flags |= O_RDWR; break;
        default: return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        if (create) { flags |= O_CREAT; }
        if (options.creation == file_creation::create_new) { flags |= O_EXCL; }
        if (atomic_truncate) { flags |= O_TRUNC; truncate = false; }
        if (options.write_through) { flags |= O_SYNC; }
#ifdef O_DIRECT
        if (options.direct_io) { flags |= O_DIRECT; }
#else
        if (options.direct_io) { return std::unexpected(std::make_error_code(std::errc::operation_not_supported)); }
#endif
        auto mode = options.permissions == std::filesystem::perms::unknown ? 0660 : static_cast<mode_t>(options.permissions);
        int fd;
        do { fd = ::open(path.c_str(), flags, mode); } while (fd < 0 && errno == EINTR);
        if (fd < 0) { return std::unexpected(std::error_code(errno, std::generic_category())); }
        return file::adopt(fd, options.direct_io);
    }

    inline std::error_code truncate_read_only(handle h)
    {
#if defined(__linux__)
        // Resolve the locked inode, not a pathname another writer may have replaced.
        std::error_code error;
        std::filesystem::resize_file("/proc/self/fd/" + std::to_string(h.fd), 0, error);
        return error;
#else
        return std::make_error_code(std::errc::invalid_argument);
#endif
    }

    inline std::error_code copy_metadata(LLFIO_V2_NAMESPACE::stat_t & info,
        LLFIO_V2_NAMESPACE::file_handle const &, LLFIO_V2_NAMESPACE::file_handle & target)
    {
        auto mode = info.st_perms & (S_IRWXU | S_IRWXG | S_IRWXO);
        if ((mode & S_IRUSR) && !(mode & S_IWUSR)) { mode &= ~(S_IWGRP | S_IWOTH); }
        info.st_perms = mode;
        auto stamped = info.stamp(target, LLFIO_V2_NAMESPACE::stat_t::want::perms);
        return stamped ? std::error_code{} : make_error_code(stamped.error());
    }

    inline std::error_code translate(std::error_code error) { return error; }
    inline bool is_eof(std::error_code) { return false; }

    inline std::expected<file_timestamp, std::error_code> modified(LLFIO_V2_NAMESPACE::file_handle const & stream)
    {
        // LLFIO stat_t uses system_clock, which rounds to microseconds in libc++.
        struct stat info;
        if (::fstat(stream.native_handle().fd, &info) != 0)
        {
            return std::unexpected(std::error_code(errno, std::generic_category()));
        }
#if defined(__APPLE__)
        auto time = info.st_mtimespec;
#else
        auto time = info.st_mtim;
#endif
        return file_timestamp(std::chrono::seconds(time.tv_sec)) + std::chrono::nanoseconds(time.tv_nsec);
    }
}
