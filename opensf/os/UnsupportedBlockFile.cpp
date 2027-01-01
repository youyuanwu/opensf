module opensf.os.block_file;
import std;

namespace opensf::os
{
    std::error_code enable_sparse(file &)
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }

    std::error_code preallocate(file &, std::uint64_t)
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }

    std::error_code punch_hole(file &, std::uint64_t, std::uint64_t)
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }

    std::expected<extent_batch, std::error_code> query_extents(file const &, std::uint64_t, std::uint64_t)
    {
        return std::unexpected(std::make_error_code(std::errc::operation_not_supported));
    }
}
