#pragma once

#include <filesystem>
#include <opensf/utf16.h>
#include <vector>

namespace ktl::file
{
    std::expected<std::filesystem::path, std::errc> native_path(opensf::utf16::view input);
    std::error_code list(const std::filesystem::path& path, std::filesystem::file_type type,
                         std::vector<opensf::utf16::string>& names);
}
