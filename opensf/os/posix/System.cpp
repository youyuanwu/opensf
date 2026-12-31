module;

#include <netdb.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

module opensf.os.system;
import std;
import opensf.os.error;

namespace opensf::os
{
    std::int64_t timestamp() noexcept
    {
        // Lease timestamps use the raw clock's epoch, not steady_clock's.
        timespec now{};
        if (::clock_gettime(CLOCK_MONOTONIC_RAW, &now) != 0) std::terminate();
        return (std::chrono::seconds(now.tv_sec) + std::chrono::nanoseconds(now.tv_nsec)).count();
    }

    std::int64_t timestamp_frequency() noexcept
    {
        return std::chrono::nanoseconds::period::den;
    }

    bool calendar_time(std::time_t seconds, bool local, std::tm & result) noexcept
    {
        return (local ? ::localtime_r(&seconds, &result) : ::gmtime_r(&seconds, &result)) != nullptr;
    }

    void secure_erase(std::span<std::byte> buffer) noexcept
    {
        if (buffer.empty()) return;
#if defined(__APPLE__)
        ::memset_s(buffer.data(), buffer.size(), 0, buffer.size());
#else
        ::explicit_bzero(buffer.data(), buffer.size());
#endif
    }

    std::expected<std::string, std::error_code> fully_qualified_hostname()
    {
        auto host = hostname();
        if (!host) return host;
        addrinfo hints{};
        hints.ai_flags = AI_CANONNAME;
        addrinfo * addresses = nullptr;
        if (::getaddrinfo(host->c_str(), nullptr, &hints, &addresses) == 0)
        {
            std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> results(addresses, freeaddrinfo);
            if (addresses && addresses->ai_canonname) return std::string(addresses->ai_canonname);
        }
        return host;
    }

    std::size_t page_size() noexcept { return ::getpagesize(); }

    void * allocate_pages(std::size_t bytes) noexcept
    {
        auto page = page_size();
        // mprotect rounds up: the last page must not contain another allocation.
        if (bytes > std::numeric_limits<std::size_t>::max() - (page - 1)) return nullptr;
        auto size = bytes ? (bytes + page - 1) / page * page : page;
        auto address = ::operator new(size, static_cast<std::align_val_t>(page), std::nothrow);
        if (address) std::memset(address, 0, bytes);
        return address;
    }

    void free_pages(void * address) noexcept
    {
        ::operator delete(address, static_cast<std::align_val_t>(page_size()));
    }

    std::error_code protect_pages(void * address, std::size_t bytes, page_access access) noexcept
    {
        int flags;
        switch (access)
        {
        case page_access::none: flags = PROT_NONE; break;
        case page_access::read: flags = PROT_READ; break;
        case page_access::read_write: flags = PROT_READ | PROT_WRITE; break;
        case page_access::execute: flags = PROT_EXEC; break;
        case page_access::execute_read: flags = PROT_EXEC | PROT_READ; break;
        case page_access::execute_read_write: flags = PROT_EXEC | PROT_READ | PROT_WRITE; break;
        default: return std::make_error_code(std::errc::invalid_argument);
        }
        if (bytes && ::mprotect(address, bytes, flags) != 0) return errno_code();
        return {};
    }

    std::expected<std::uint64_t, std::error_code> physical_memory()
    {
        auto pages = ::sysconf(_SC_PHYS_PAGES);
        auto page_size = ::sysconf(_SC_PAGESIZE);
        if (pages <= 0 || page_size <= 0) return std::unexpected(std::make_error_code(std::errc::io_error));
        return static_cast<std::uint64_t>(pages) * page_size;
    }

    std::expected<std::chrono::milliseconds, std::error_code> uptime()
    {
        using namespace std::chrono;
        timespec elapsed{};
#if defined(__APPLE__)
        constexpr auto clock = CLOCK_MONOTONIC;
#else
        constexpr auto clock = CLOCK_BOOTTIME;
#endif
        if (::clock_gettime(clock, &elapsed) != 0)
            return std::unexpected(errno_code());
        return duration_cast<milliseconds>(seconds(elapsed.tv_sec) + nanoseconds(elapsed.tv_nsec));
    }
}
