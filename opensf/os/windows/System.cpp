module;

#include "Utf.h"
#include <time.h>

module opensf.os.system;
import std;

namespace opensf::os
{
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

    bool calendar_time(std::time_t seconds, bool local, std::tm & result) noexcept
    {
        return (local ? ::localtime_s(&result, &seconds) : ::gmtime_s(&result, &seconds)) == 0;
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
