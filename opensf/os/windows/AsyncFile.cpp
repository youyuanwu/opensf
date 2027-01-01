module;

#include <llfio/llfio.hpp>
#include <windows.h>

module opensf.os.async_file;
import std;
import opensf.os.error;

namespace opensf::os
{
    std::expected<async_file, std::error_code> async_file_service::bind(file const & source)
    {
        if (!source.is_open()) { return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor)); }
        auto original = reinterpret_cast<HANDLE>(source.native_handle());
        namespace io = LLFIO_V2_NAMESPACE;
        namespace nt = io::windows_nt_kernel;
        nt::init();
        auto query = [original](nt::FILE_INFORMATION_CLASS kind, auto & info) -> std::error_code {
            auto status = io::make_iostatus();
            auto result = nt::NtQueryInformationFile(original, &status, &info, sizeof(info), kind);
            if (result == STATUS_PENDING) { result = io::ntwait(original, status, io::deadline{}); }
            if (result < 0) { return windows_error_code(nt::win32_error_from_nt_status(result)); }
            return {};
        };
        nt::FILE_ACCESS_INFORMATION access{};
        nt::FILE_MODE_INFORMATION mode{};
        if (auto error = query(nt::FileAccessInformation, access)) { return std::unexpected(error); }
        if (auto error = query(nt::FileModeInformation, mode)) { return std::unexpected(error); }

        // DuplicateHandle would share synchronous mode and any existing IOCP association.
        constexpr ULONG write_through = 0x02, no_buffering = 0x08;
        DWORD flags = FILE_FLAG_OVERLAPPED;
        if (mode.Mode & write_through) { flags |= FILE_FLAG_WRITE_THROUGH; }
        if (mode.Mode & no_buffering)
        {
            flags |= FILE_FLAG_NO_BUFFERING;
            // ReOpenFile rejects explicit append access for unbuffered I/O.
            // Positional writes use FILE_WRITE_DATA, never append-only access.
            access.AccessFlags &= ~FILE_APPEND_DATA;
        }
        auto copy = ::ReOpenFile(original, access.AccessFlags, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, flags);
        if (copy == INVALID_HANDLE_VALUE) { return std::unexpected(last_error_code()); }
        auto cleanup = io::make_scope_exit([copy]() noexcept { ::CloseHandle(copy); });
        auto bound = adopt(reinterpret_cast<std::intptr_t>(copy));
        if (bound) { cleanup.release(); }
        return bound;
    }
}
