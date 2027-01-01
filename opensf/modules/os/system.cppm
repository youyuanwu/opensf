export module opensf.os.system;
import std;

export namespace opensf::os
{
    std::expected<std::string, std::error_code> hostname();
    std::expected<std::string, std::error_code> fully_qualified_hostname();
    std::expected<std::filesystem::path, std::error_code> executable_path();
    std::expected<std::filesystem::path, std::error_code> module_path();
    std::expected<std::uint64_t, std::error_code> physical_memory();
    std::size_t page_size() noexcept;
    enum class page_access { none, read, read_write, execute, execute_read, execute_read_write };
    // Zero-filled, independently protectable pages. Release only with free_pages.
    void * allocate_pages(std::size_t bytes) noexcept;
    void free_pages(void * address) noexcept;
    std::error_code protect_pages(void * address, std::size_t bytes, page_access access) noexcept;
    std::expected<std::chrono::milliseconds, std::error_code> uptime();
    std::int64_t timestamp() noexcept;
    std::int64_t timestamp_frequency() noexcept;
    // Convert a counter or interval to 100 ns ticks. Only wall-aligned counters need the offset.
    std::int64_t timestamp_to_ticks(std::int64_t value, std::int64_t wall_clock_offset = 0) noexcept;
    bool calendar_time(std::time_t seconds, bool local, std::tm & result) noexcept;
    unsigned processor_count() noexcept;
    struct processor_id
    {
        unsigned index;
        std::uint16_t group = 0;
        bool operator==(processor_id const &) const = default;
    };
    // Return the number written, in increasing CPU order within the calling thread's group.
    std::expected<std::size_t, std::error_code> allowed_processors(std::span<processor_id> output) noexcept;
    std::error_code pin_current_thread(processor_id processor) noexcept;
    void secure_erase(std::span<std::byte> buffer) noexcept;
}

namespace opensf::os::detail
{
    bool local_calendar_time(std::time_t seconds, std::tm & result) noexcept;
}
