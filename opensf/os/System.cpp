module;

#include <asio/ip/host_name.hpp>
#include <whereami.h>
#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

module opensf.os.system;
import std;

namespace opensf::os
{
    std::expected<std::string, std::error_code> hostname()
    {
        asio::error_code error;
        auto name = asio::ip::host_name(error);
        if (error) return std::unexpected(error);
        return name;
    }

    static std::expected<std::filesystem::path, std::error_code> read_path(int (*query)(char *, int, int *))
    {
        std::u8string path(256, u8'\0');
        for (;;)
        {
            auto length = query(reinterpret_cast<char *>(path.data()), static_cast<int>(path.size()), nullptr);
            if (length <= 0) return std::unexpected(std::make_error_code(std::errc::io_error));
            bool fits = static_cast<std::size_t>(length) <= path.size();
            path.resize(length);
            if (fits) return std::filesystem::path(path);
        }
    }

    std::expected<std::filesystem::path, std::error_code> executable_path()
    {
        return read_path(wai_getExecutablePath);
    }

    std::expected<std::filesystem::path, std::error_code> module_path()
    {
        return read_path(wai_getModulePath);
    }

    std::expected<std::uint64_t, std::error_code> physical_memory()
    {
#if defined(_WIN32)
        MEMORYSTATUSEX info{sizeof(info)};
        if (!::GlobalMemoryStatusEx(&info))
            return std::unexpected(std::error_code(::GetLastError(), std::system_category()));
        return info.ullTotalPhys;
#else
        auto pages = ::sysconf(_SC_PHYS_PAGES);
        auto page_size = ::sysconf(_SC_PAGESIZE);
        if (pages <= 0 || page_size <= 0) return std::unexpected(std::make_error_code(std::errc::io_error));
        return static_cast<std::uint64_t>(pages) * page_size;
#endif
    }

    unsigned processor_count() noexcept
    {
        return (std::max)(1u, std::thread::hardware_concurrency());
    }
}
