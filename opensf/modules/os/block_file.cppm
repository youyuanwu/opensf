export module opensf.os.block_file;
import std;
export import opensf.os.file;

export namespace opensf::os
{
    struct file_extent
    {
        std::uint64_t logical;
        std::uint64_t physical;
        std::uint64_t length;
        bool mapped; // True only when a physical address is available.
    };

    struct extent_batch
    {
        std::array<file_extent, 32> entries;
        std::size_t count;
        std::uint64_t next; // Zero when the requested range is exhausted.
    };

    // Enable sparse growth without changing EOF or existing data.
    std::error_code enable_sparse(file & target);
    // Both allocation operations leave the logical end of file unchanged.
    std::error_code preallocate(file & target, std::uint64_t size);
    std::error_code punch_hole(file & target, std::uint64_t offset, std::uint64_t length);
    std::expected<extent_batch, std::error_code> query_extents(
        file const & target, std::uint64_t offset, std::uint64_t length);
}
