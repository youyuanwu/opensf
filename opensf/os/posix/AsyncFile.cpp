module;

#include <sys/stat.h>
#include <unistd.h>

module opensf.os.async_file;
import std;
import opensf.os.error;

namespace opensf::os
{
    std::expected<async_file, std::error_code> async_file_service::bind(file const & source)
    {
        auto copy = source.duplicate_handle();
        if (!copy) { return std::unexpected(copy.error()); }
        // Validate the descriptor Asio will own, even if the caller reuses the original.
        struct descriptor
        {
            int fd;
            ~descriptor() { if (fd >= 0) { ::close(fd); } }
        } owned{static_cast<int>(*copy)};
        struct stat info{};
        if (::fstat(owned.fd, &info) != 0) { return std::unexpected(errno_code()); }
        if (S_ISBLK(info.st_mode)) { return std::unexpected(std::make_error_code(std::errc::not_supported)); }
        auto bound = adopt(owned.fd);
        if (bound) { owned.fd = -1; }
        return bound;
    }
}
