#pragma once

#include "Common/FileProperties.h"
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <system_error>

namespace Common::FileAdapters
{
    std::filesystem::path NativePath(std::wstring const & path);
    std::wstring SfPath(std::filesystem::path const & path);
    std::uint32_t ToWin32Error(std::error_code error);
    std::error_code RenamePath(std::filesystem::path const & source, std::filesystem::path const & destination,
        bool overwrite, std::filesystem::file_type type);
    bool ReadProperties(std::filesystem::directory_entry const & entry, FileProperties & data);
    std::expected<std::filesystem::file_status, std::error_code> FileStatus(std::filesystem::path const & path);
}
