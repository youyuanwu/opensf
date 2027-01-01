module;

#include <fcntl.h>
#include <linux/fiemap.h>
#include <linux/fs.h>
#include <sys/ioctl.h>

module opensf.os.block_file;
import std;
import opensf.os.error;

namespace opensf::os
{
    constexpr auto max_offset = std::numeric_limits<off_t>::max();

    std::error_code enable_sparse(file & target)
    {
        // Linux files already support sparse growth without an attribute change.
        return target.is_open() ? std::error_code{} : std::make_error_code(std::errc::bad_file_descriptor);
    }

    std::error_code preallocate(file & target, std::uint64_t size)
    {
        if (!size || size > max_offset) { return std::make_error_code(std::errc::invalid_argument); }
        if (::fallocate(static_cast<int>(target.native_handle()), FALLOC_FL_KEEP_SIZE, 0, size) < 0)
        {
            return errno_code();
        }
        return {};
    }

    std::error_code punch_hole(file & target, std::uint64_t offset, std::uint64_t length)
    {
        if (!length || offset > max_offset || length > max_offset - offset)
        {
            return std::make_error_code(std::errc::invalid_argument);
        }
        if (::fallocate(static_cast<int>(target.native_handle()), FALLOC_FL_KEEP_SIZE | FALLOC_FL_PUNCH_HOLE,
                        offset, length) < 0)
        {
            return errno_code();
        }
        return {};
    }

    std::expected<extent_batch, std::error_code> query_extents(
        file const & target, std::uint64_t offset, std::uint64_t length)
    {
        if (offset > max_offset || length > max_offset - offset)
        {
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }
        extent_batch batch{};
        if (!length) { return batch; }
        constexpr auto capacity = std::tuple_size_v<decltype(batch.entries)>;
        alignas(fiemap) std::byte storage[sizeof(fiemap) + capacity * sizeof(fiemap_extent)];
        auto map = ::new (storage) fiemap{};
        map->fm_start = offset;
        map->fm_length = length;
        map->fm_flags = FIEMAP_FLAG_SYNC;
        map->fm_extent_count = capacity;
        if (::ioctl(static_cast<int>(target.native_handle()), FS_IOC_FIEMAP, map) < 0)
        {
            return std::unexpected(errno_code());
        }
        batch.count = map->fm_mapped_extents;
        for (std::size_t i = 0; i < batch.count; ++i)
        {
            auto const & extent = map->fm_extents[i];
            constexpr auto unmapped = FIEMAP_EXTENT_NOT_ALIGNED | FIEMAP_EXTENT_DELALLOC | FIEMAP_EXTENT_UNKNOWN;
            batch.entries[i] = {extent.fe_logical, extent.fe_physical, extent.fe_length, !(extent.fe_flags & unmapped)};
        }
        if (batch.count)
        {
            auto const & last = map->fm_extents[batch.count - 1];
            auto next = last.fe_logical + last.fe_length;
            if (next <= offset) { return std::unexpected(std::make_error_code(std::errc::io_error)); }
            if (!(last.fe_flags & FIEMAP_EXTENT_LAST) && next < offset + length) { batch.next = next; }
        }
        return batch;
    }
}
