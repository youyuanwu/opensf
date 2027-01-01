module;

#include <asio/ip/host_name.hpp>
#include <whereami.h>

module opensf.os.system;
import std;

namespace opensf::os
{
    bool calendar_time(std::time_t unix_seconds, bool local, std::tm & result) noexcept
    {
        if (local) return detail::local_calendar_time(unix_seconds, result);

        // The Windows CRT rejects negative Unix timestamps, including valid SF dates.
        using namespace std::chrono;
        auto const instant = sys_seconds{seconds{unix_seconds}};
        if (instant < sys_days{year::min()/January/1} || instant >= sys_days{year::max()/December/31} + days{1})
            return false;
        auto const day = floor<days>(instant);
        year_month_day const date{day};
        hh_mm_ss const time{instant - day};
        result = {};
        result.tm_year = int(date.year()) - 1900;
        result.tm_mon = unsigned(date.month()) - 1;
        result.tm_mday = unsigned(date.day());
        result.tm_wday = weekday{day}.c_encoding();
        result.tm_yday = (day - sys_days{date.year()/January/1}).count();
        result.tm_hour = time.hours().count();
        result.tm_min = time.minutes().count();
        result.tm_sec = time.seconds().count();
        return true;
    }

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

    unsigned processor_count() noexcept
    {
        return (std::max)(1u, std::thread::hardware_concurrency());
    }
}
