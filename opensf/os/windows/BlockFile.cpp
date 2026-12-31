module;

#include <windows.h>
#include <winioctl.h>

module opensf.os.block_file;
import std;

namespace opensf::os
{
    namespace
    {
        constexpr auto max_offset = std::numeric_limits<std::int64_t>::max();

        HANDLE handle(file const & target)
        {
            return reinterpret_cast<HANDLE>(target.native_handle());
        }

        std::error_code file_error() { return {static_cast<int>(::GetLastError()), std::system_category()}; }

        std::error_code control(HANDLE file, DWORD code, void * input, DWORD size,
                                void * output, DWORD capacity, DWORD & bytes)
        {
            // An adopted handle may be overlapped. Suppress completion-port delivery
            // for this synchronous request so no packet retains our stack address.
            auto event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
            if (!event) { return file_error(); }
            OVERLAPPED request{};
            request.hEvent = reinterpret_cast<HANDLE>(reinterpret_cast<std::uintptr_t>(event) | 1);
            auto ok = ::DeviceIoControl(file, code, input, size, output, capacity, &bytes, &request);
            if (!ok && ::GetLastError() == ERROR_IO_PENDING)
            {
                ok = ::GetOverlappedResult(file, &request, &bytes, TRUE);
            }
            auto error = ok ? std::error_code{} : file_error();
            ::CloseHandle(event);
            return error;
        }
    }

    std::error_code enable_sparse(file & target)
    {
        DWORD bytes{};
        return control(handle(target), FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, bytes);
    }

    std::error_code preallocate(file & target, std::uint64_t size)
    {
        if (!size || size > max_offset) { return std::make_error_code(std::errc::invalid_argument); }
        auto file = handle(target);
        FILE_STANDARD_INFO current{};
        if (!::GetFileInformationByHandleEx(file, FileStandardInfo, &current, sizeof(current))) { return file_error(); }
        // FileAllocationInfo truncates EOF if asked to shrink below it.
        FILE_ALLOCATION_INFO allocation{};
        allocation.AllocationSize.QuadPart = static_cast<LONGLONG>(size);
        if (allocation.AllocationSize.QuadPart <= current.EndOfFile.QuadPart ||
            allocation.AllocationSize.QuadPart <= current.AllocationSize.QuadPart) { return {}; }
        if (!::SetFileInformationByHandle(file, FileAllocationInfo, &allocation, sizeof(allocation))) { return file_error(); }
        return {};
    }

    std::error_code punch_hole(file & target, std::uint64_t offset, std::uint64_t length)
    {
        if (!length || offset > max_offset || length > max_offset - offset)
        {
            return std::make_error_code(std::errc::invalid_argument);
        }
        if (auto error = enable_sparse(target)) { return error; }
        FILE_ZERO_DATA_INFORMATION range{};
        range.FileOffset.QuadPart = static_cast<LONGLONG>(offset);
        range.BeyondFinalZero.QuadPart = static_cast<LONGLONG>(offset + length);
        DWORD bytes{};
        return control(handle(target), FSCTL_SET_ZERO_DATA, &range, sizeof(range), nullptr, 0, bytes);
    }

    std::expected<extent_batch, std::error_code> query_extents(
        file const & target, std::uint64_t offset, std::uint64_t length)
    {
        if (offset > max_offset || length > max_offset - offset)
        {
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        extent_batch batch{};
        if (!length) { return batch; }
        FILE_ALLOCATED_RANGE_BUFFER query{};
        query.FileOffset.QuadPart = static_cast<LONGLONG>(offset);
        query.Length.QuadPart = static_cast<LONGLONG>(length);
        std::array<FILE_ALLOCATED_RANGE_BUFFER, std::tuple_size_v<decltype(batch.entries)>> ranges{};
        DWORD bytes{};
        auto error = control(handle(target), FSCTL_QUERY_ALLOCATED_RANGES, &query, sizeof(query),
                             ranges.data(), sizeof(ranges), bytes);
        if (error && error.value() != ERROR_MORE_DATA) { return std::unexpected(error); }
        auto invalid = std::unexpected(std::make_error_code(std::errc::io_error));
        if (bytes > sizeof(ranges) || bytes % sizeof(query)) { return invalid; }
        auto next = offset;
        for (auto const & range : std::span(ranges).first(bytes / sizeof(query)))
        {
            if (range.FileOffset.QuadPart < 0 || range.Length.QuadPart <= 0) { return invalid; }
            // NTFS can round the request to allocation boundaries.
            auto start = static_cast<std::uint64_t>(range.FileOffset.QuadPart);
            auto end = std::min(offset + length, start + static_cast<std::uint64_t>(range.Length.QuadPart));
            start = std::max(start, next);
            if (start >= end) { continue; }
            batch.entries[batch.count++] = {start, 0, end - start, false};
            next = end;
        }
        if (error && next == offset) { return invalid; }
        if (error && next < offset + length) { batch.next = next; }
        return batch;
    }
}
