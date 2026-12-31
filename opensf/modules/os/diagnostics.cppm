export module opensf.os.diagnostics;
import std;

export namespace opensf::os
{
    // The returned frames borrow the buffer. The capture function consumes one slot.
    std::span<void *> capture_stack(std::span<void *> buffer, std::size_t skip = 0) noexcept;
    std::string file_access_diagnostics(std::filesystem::path const & path);
}
