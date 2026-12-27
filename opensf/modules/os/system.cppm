export module opensf.os.system;
import std;

export namespace opensf::os
{
    std::expected<std::string, std::error_code> hostname();
    std::expected<std::filesystem::path, std::error_code> executable_path();
    std::expected<std::filesystem::path, std::error_code> module_path();
    std::expected<std::uint64_t, std::error_code> physical_memory();
    unsigned processor_count() noexcept;
}
