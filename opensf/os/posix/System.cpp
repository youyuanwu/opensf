module;

#include <netdb.h>
#include <sched.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

module opensf.os.system;
import std;
import opensf.os.error;

namespace opensf::os
{
#if defined(__linux__)
    namespace
    {
        using cpu_mask = std::unique_ptr<cpu_set_t, decltype([](cpu_set_t * p) { CPU_FREE(p); })>;
    }

    std::expected<std::size_t, std::error_code> allowed_processors(std::span<processor_id> output) noexcept
    {
        // Even a small cpuset needs enough space for the kernel's entire CPU mask.
        for (unsigned capacity = CPU_SETSIZE; ; capacity *= 2)
        {
            cpu_mask mask(CPU_ALLOC(capacity));
            if (!mask) return std::unexpected(std::make_error_code(std::errc::not_enough_memory));
            auto bytes = CPU_ALLOC_SIZE(capacity);
            if (::sched_getaffinity(0, bytes, mask.get()) != 0)
            {
                auto error = errno_code();
                if (error == std::errc::invalid_argument && capacity <= std::numeric_limits<int>::max() / 2)
                    continue;
                return std::unexpected(error);
            }
            std::size_t count = 0;
            for (unsigned cpu = 0; cpu < capacity && count < output.size(); ++cpu)
            {
                if (CPU_ISSET_S(cpu, bytes, mask.get())) output[count++] = {cpu};
            }
            return count;
        }
    }

    std::error_code pin_current_thread(processor_id processor) noexcept
    {
        if (processor.group || processor.index >= std::numeric_limits<int>::max())
            return std::make_error_code(std::errc::invalid_argument);

        cpu_set_t local;
        cpu_mask large;
        auto bytes = sizeof(local);
        if (processor.index >= CPU_SETSIZE)
        {
            large.reset(CPU_ALLOC(processor.index + 1));
            if (!large) return std::make_error_code(std::errc::not_enough_memory);
            bytes = CPU_ALLOC_SIZE(processor.index + 1);
        }
        auto mask = large ? large.get() : &local;
        CPU_ZERO_S(bytes, mask);
        CPU_SET_S(processor.index, bytes, mask);
        if (::sched_setaffinity(0, bytes, mask) != 0) return errno_code();
        return {};
    }
#else
    std::expected<std::size_t, std::error_code> allowed_processors(std::span<processor_id>) noexcept
    {
        return std::unexpected(std::make_error_code(std::errc::operation_not_supported));
    }

    std::error_code pin_current_thread(processor_id) noexcept
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }
#endif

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

    std::int64_t timestamp_to_ticks(std::int64_t value, std::int64_t) noexcept
    {
        // Preserve the raw lease epoch and avoid rounding long uptimes through double.
        return value / 100;
    }

    bool detail::local_calendar_time(std::time_t seconds, std::tm & result) noexcept
    {
        return ::localtime_r(&seconds, &result) != nullptr;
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
