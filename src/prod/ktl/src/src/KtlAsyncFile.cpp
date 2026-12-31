#include "Common/Global.h"
#include <sys/stat.h>
#include <unistd.h>
#include <ktl.h>
#include "KtlAsyncFile.h"

import std;

namespace ktl
{
    opensf::os::async_file_service& AsyncFileBinding::Service()
    {
        static auto service = Common::make_global<opensf::os::async_file_service>();
        return *service;
    }

    std::expected<AsyncFileBinding, std::error_code> AsyncFileBinding::Bind(int fd)
    try
    {
        struct stat info;
        if (fstat(fd, &info) != 0) { return std::unexpected(std::error_code(errno, std::generic_category())); }
        if (S_ISBLK(info.st_mode)) { return std::unexpected(std::make_error_code(std::errc::not_supported)); }

        // Accepted operations must survive close and reuse of the caller's descriptor.
        auto copy = opensf::os::file::borrow(fd).duplicate_handle();
        if (!copy) { return std::unexpected(copy.error()); }
        KFinally([&] { if (*copy >= 0) { close(static_cast<int>(*copy)); } });
        auto bound = Service().adopt(*copy);
        if (!bound) { return std::unexpected(bound.error()); }
        return AsyncFileBinding{std::move(*bound), static_cast<int>(std::exchange(*copy, -1))};
    }
    catch (std::bad_alloc const&) { return std::unexpected(std::make_error_code(std::errc::not_enough_memory)); }
    catch (std::system_error const& error) { return std::unexpected(error.code()); }
}
