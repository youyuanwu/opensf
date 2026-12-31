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
    std::expected<std::chrono::milliseconds, std::error_code> uptime();
    std::int64_t timestamp() noexcept;
    std::int64_t timestamp_frequency() noexcept;
    bool calendar_time(std::time_t seconds, bool local, std::tm & result) noexcept;
    unsigned processor_count() noexcept;
    void secure_erase(std::span<std::byte> buffer) noexcept;
}
