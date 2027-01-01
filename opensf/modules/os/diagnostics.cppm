export module opensf.os.diagnostics;
import std;

export namespace opensf::os
{
    // The returned frames borrow the buffer. The capture function consumes one slot.
    std::span<void *> capture_stack(std::span<void *> buffer, std::size_t skip = 0) noexcept;

    // Owns the display names in frame order. Lookup failure leaves the stack empty.
    class stack_symbols
    {
    public:
        stack_symbols() noexcept = default;
        explicit stack_symbols(std::span<void * const> frames) noexcept;
        char const * operator[](std::size_t index) const noexcept
        {
            return names_ && index < count_ ? names_[index] : nullptr;
        }

    private:
        std::unique_ptr<char *[], decltype(&std::free)> names_{nullptr, &std::free};
        std::size_t count_ = 0;
    };

    std::string file_access_diagnostics(std::filesystem::path const & path);
}
