module;

#include "Utf.h"
#include <time.h>

module opensf.os.system;
import std;

namespace opensf::os
{
    std::expected<std::size_t, std::error_code> allowed_processors(std::span<processor_id> output) noexcept
    {
        GROUP_AFFINITY affinity{};
        if (!::GetThreadGroupAffinity(::GetCurrentThread(), &affinity))
            return std::unexpected(windows::last_error());
        std::size_t count = 0;
        while (affinity.Mask && count < output.size())
        {
            output[count++] = {static_cast<unsigned>(std::countr_zero(affinity.Mask)), affinity.Group};
            affinity.Mask &= affinity.Mask - 1;
        }
        return count;
    }

    std::error_code pin_current_thread(processor_id processor) noexcept
    {
        if (processor.index >= std::numeric_limits<KAFFINITY>::digits)
            return std::make_error_code(std::errc::invalid_argument);
        GROUP_AFFINITY affinity{};
        affinity.Group = processor.group;
        affinity.Mask = KAFFINITY{1} << processor.index;
        if (!::SetThreadGroupAffinity(::GetCurrentThread(), &affinity, nullptr)) return windows::last_error();
        return {};
    }

    std::int64_t timestamp() noexcept
    {
        LARGE_INTEGER value;
        if (!::QueryPerformanceCounter(&value)) std::terminate();
        return value.QuadPart;
    }

    std::int64_t timestamp_frequency() noexcept
    {
        LARGE_INTEGER value;
        if (!::QueryPerformanceFrequency(&value)) std::terminate();
        return value.QuadPart;
    }

    std::int64_t timestamp_to_ticks(std::int64_t value, std::int64_t wall_clock_offset) noexcept
    {
        static double const ticks_per_count = 10'000'000.0 / timestamp_frequency();
        return static_cast<std::int64_t>(value * ticks_per_count) + wall_clock_offset;
    }

    bool detail::local_calendar_time(std::time_t seconds, std::tm & result) noexcept
    {
        return ::localtime_s(&result, &seconds) == 0;
    }

    void secure_erase(std::span<std::byte> buffer) noexcept
    {
        if (!buffer.empty()) ::SecureZeroMemory(buffer.data(), buffer.size());
    }

    std::expected<std::string, std::error_code> fully_qualified_hostname()
    {
        DWORD size = 0;
        ::GetComputerNameExW(ComputerNameDnsFullyQualified, nullptr, &size);
        if (!size) return std::unexpected(windows::last_error());
        std::wstring name(size, L'\0');
        if (!::GetComputerNameExW(ComputerNameDnsFullyQualified, name.data(), &size))
            return std::unexpected(windows::last_error());
        return windows::utf8(std::wstring_view(name).substr(0, size));
    }

    std::size_t page_size() noexcept
    {
        SYSTEM_INFO info{};
        ::GetSystemInfo(&info);
        return info.dwPageSize;
    }

    void * allocate_pages(std::size_t bytes) noexcept
    {
        return ::VirtualAlloc(nullptr, bytes ? bytes : 1, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    }

    void free_pages(void * address) noexcept
    {
        if (address && !::VirtualFree(address, 0, MEM_RELEASE)) std::terminate();
    }

    std::error_code protect_pages(void * address, std::size_t bytes, page_access access) noexcept
    {
        DWORD flags;
        switch (access)
        {
        case page_access::none: flags = PAGE_NOACCESS; break;
        case page_access::read: flags = PAGE_READONLY; break;
        case page_access::read_write: flags = PAGE_READWRITE; break;
        case page_access::execute: flags = PAGE_EXECUTE; break;
        case page_access::execute_read: flags = PAGE_EXECUTE_READ; break;
        case page_access::execute_read_write: flags = PAGE_EXECUTE_READWRITE; break;
        default: return std::make_error_code(std::errc::invalid_argument);
        }
        DWORD previous;
        if (bytes && !::VirtualProtect(address, bytes, flags, &previous)) return windows::last_error();
        return {};
    }

    std::expected<std::uint64_t, std::error_code> physical_memory()
    {
        MEMORYSTATUSEX info{sizeof(info)};
        if (!::GlobalMemoryStatusEx(&info)) return std::unexpected(windows::last_error());
        return info.ullTotalPhys;
    }

    std::expected<std::chrono::milliseconds, std::error_code> uptime()
    {
        return std::chrono::milliseconds(::GetTickCount64());
    }
}
