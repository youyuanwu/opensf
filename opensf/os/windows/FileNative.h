#pragma once

#include <windows.h>

namespace opensf::os::native_file
{
    using handle = LLFIO_V2_NAMESPACE::native_handle_type;

    inline std::intptr_t value(handle h) { return reinterpret_cast<std::intptr_t>(h.h); }
    inline handle attach(std::intptr_t value, handle::disposition flags)
    {
        return {flags, reinterpret_cast<decltype(handle::h)>(value)};
    }

    inline std::error_code position(handle h, std::uint64_t & offset, bool set)
    {
        LARGE_INTEGER distance{}, result;
        if (set) { distance.QuadPart = static_cast<LONGLONG>(offset); }
        if (!::SetFilePointerEx(h.h, distance, &result, set ? FILE_BEGIN : FILE_CURRENT))
        {
            return {static_cast<int>(::GetLastError()), std::system_category()};
        }
        offset = result.QuadPart;
        return {};
    }

    inline std::error_code lock_error() { return std::make_error_code(std::errc::resource_unavailable_try_again); }

    inline std::expected<std::intptr_t, std::error_code> duplicate(std::intptr_t value)
    {
        HANDLE copy;
        if (!::DuplicateHandle(::GetCurrentProcess(), reinterpret_cast<HANDLE>(value),
            ::GetCurrentProcess(), &copy, 0, false, DUPLICATE_SAME_ACCESS))
        {
            return std::unexpected(std::error_code(::GetLastError(), std::system_category()));
        }
        return reinterpret_cast<std::intptr_t>(copy);
    }

    inline std::expected<file, std::error_code> open_special(
        std::filesystem::path const & path, file_options & options, bool & truncate)
    {
        if (options.share == file_share::unspecified && !options.extra_attributes &&
            (options.access == file_access::read || options.access == file_access::read_write)) { return file{}; }
        DWORD access;
        switch (options.access)
        {
        case file_access::read: access = GENERIC_READ; break;
        case file_access::write: access = GENERIC_WRITE; break;
        case file_access::read_write: access = GENERIC_READ | GENERIC_WRITE; break;
        case file_access::read_attributes: access = FILE_READ_ATTRIBUTES; break;
        case file_access::remove: access = DELETE; break;
        case file_access::all: access = GENERIC_ALL; break;
        default: return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        DWORD creation;
        switch (options.creation)
        {
        case file_creation::create_new: creation = CREATE_NEW; break;
        case file_creation::open_existing: creation = OPEN_EXISTING; break;
        case file_creation::open_or_create: creation = OPEN_ALWAYS; break;
        case file_creation::create_always: creation = options.lock == file_lock::none ? CREATE_ALWAYS : OPEN_ALWAYS; break;
        case file_creation::truncate_existing: creation = options.lock == file_lock::none ? TRUNCATE_EXISTING : OPEN_EXISTING; break;
        default: return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        auto share = options.share == file_share::unspecified ? file_share::all : options.share;
        auto flags = options.extra_attributes | (options.direct_io ? FILE_FLAG_NO_BUFFERING : 0);
        if (options.write_through) { flags |= FILE_FLAG_WRITE_THROUGH; }
        if (creation == CREATE_ALWAYS || creation == TRUNCATE_EXISTING) { truncate = false; }
        auto h = ::CreateFileW(path.c_str(), access, static_cast<DWORD>(share), nullptr, creation, flags, nullptr);
        if (h == INVALID_HANDLE_VALUE) { return std::unexpected(std::error_code(::GetLastError(), std::system_category())); }
        return file::adopt(reinterpret_cast<std::intptr_t>(h), options.direct_io);
    }

    inline std::error_code truncate_read_only(handle) { return std::make_error_code(std::errc::permission_denied); }

    inline std::error_code copy_metadata(LLFIO_V2_NAMESPACE::stat_t &,
        LLFIO_V2_NAMESPACE::file_handle const & source, LLFIO_V2_NAMESPACE::file_handle & target)
    {
        FILE_BASIC_INFO info{};
        if (!::GetFileInformationByHandleEx(source.native_handle().h, FileBasicInfo, &info, sizeof(info)) ||
            !::SetFileInformationByHandle(target.native_handle().h, FileBasicInfo, &info, sizeof(info)))
        {
            return {static_cast<int>(::GetLastError()), std::system_category()};
        }
        return {};
    }

    inline std::error_code translate(std::error_code error)
    {
        if (error.category() != ntkernel_error_category::ntkernel_category()) { return error; }
        auto code = LLFIO_V2_NAMESPACE::windows_nt_kernel::win32_error_from_nt_status(error.value());
        return {static_cast<int>(code), std::system_category()};
    }

    inline bool is_eof(std::error_code error)
    {
        return error.category() == std::system_category() && error.value() == ERROR_HANDLE_EOF;
    }

    inline std::expected<file_timestamp, std::error_code> modified(LLFIO_V2_NAMESPACE::file_handle const & stream)
    {
        LLFIO_V2_NAMESPACE::stat_t info(nullptr);
        auto status = info.fill(stream, LLFIO_V2_NAMESPACE::stat_t::want::mtim);
        if (!status) { return std::unexpected(translate(make_error_code(status.error()))); }
        return std::chrono::time_point_cast<file_timestamp::duration>(info.st_mtim);
    }
}
