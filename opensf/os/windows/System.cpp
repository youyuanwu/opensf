module;

#include "Utf.h"

module opensf.os.system;
import std;

namespace opensf::os
{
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
