#pragma once

#include <chrono>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <system_error>

namespace Common::FilePlatform
{
    std::filesystem::path NativePath(std::wstring const & path);
    std::wstring SfPath(std::filesystem::path const & path);
    std::uint32_t ToWin32Error(std::error_code error);
    using SystemTime = std::chrono::sys_time<std::filesystem::file_time_type::duration>;
    SystemTime ToSystemTime(std::filesystem::file_time_type time);
    std::expected<std::filesystem::file_status, std::error_code> FileStatus(std::filesystem::path const & path);
}
