#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <system_error>
#include <sys/uio.h>

namespace ktl::kxm
{
    enum class Direction { Read, Write };

    // The request owns the descriptors; partial transfers advance them in place.
    std::expected<std::size_t, std::error_code> Transfer(
        int fd, Direction direction, std::span<iovec> buffers, std::uint64_t offset);
}

std::expected<int, std::error_code> GetDirectDiskDeviceFD(const char* fileName);
