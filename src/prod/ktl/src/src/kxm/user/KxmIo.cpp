#include "KxmIo.h"
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <mntent.h>
#include <sys/stat.h>
#include <utility>

import opensf.os.error;

std::expected<std::size_t, std::error_code> ktl::kxm::Transfer(
    int fd, Direction direction, std::span<iovec> buffers, std::uint64_t offset)
{
    std::size_t transferred = 0;
    while (!buffers.empty())
    {
        if (!std::in_range<off_t>(offset)) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        const auto count = static_cast<int>(buffers.size());
        auto result = direction == Direction::Read
            ? preadv(fd, buffers.data(), count, offset)
            : pwritev(fd, buffers.data(), count, offset);
        if (result < 0)
        {
            auto error = opensf::os::errno_code();
            if (error == std::errc::interrupted) { continue; }
            return std::unexpected(error);
        }
        if (!result)
        {
            if (direction == Direction::Read) { break; }
            return std::unexpected(std::make_error_code(std::errc::io_error));
        }
        auto consumed = static_cast<std::size_t>(result);
        offset += consumed;
        transferred += consumed;
        while (!buffers.empty() && consumed >= buffers.front().iov_len)
        {
            consumed -= buffers.front().iov_len;
            buffers = buffers.subspan(1);
        }
        if (consumed)
        {
            auto& next = buffers.front();
            next.iov_base = static_cast<std::byte*>(next.iov_base) + consumed;
            next.iov_len -= consumed;
        }
    }
    return transferred;
}

std::expected<int, std::error_code> GetDirectDiskDeviceFD(const char* fileName)
{
    struct stat info;
    if (stat(fileName, &info) != 0) { return std::unexpected(opensf::os::errno_code()); }
    auto device = info.st_dev;
    std::unique_ptr<FILE, decltype(&endmntent)> mounts(setmntent("/proc/mounts", "r"), &endmntent);
    if (!mounts) { return std::unexpected(opensf::os::errno_code()); }
    mntent entry;
    char buffer[4096];
    while (getmntent_r(mounts.get(), &entry, buffer, sizeof(buffer)))
    {
        if (stat(entry.mnt_dir, &info) != 0 || info.st_dev != device || !std::strstr(entry.mnt_fsname, "/dev/"))
        {
            continue;
        }
        int fd = open(entry.mnt_fsname, O_RDWR | O_SYNC | O_DIRECT | O_CLOEXEC);
        if (fd < 0) { return std::unexpected(opensf::os::errno_code()); }
        return fd;
    }
    return std::unexpected(std::make_error_code(std::errc::no_such_device));
}
