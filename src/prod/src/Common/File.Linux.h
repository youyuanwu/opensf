#pragma once

#include <filesystem>
#include <system_error>
#include "Common/FileProperties.h"

namespace Common::FilePlatform
{
    std::error_code RenamePath(std::filesystem::path const & source, std::filesystem::path const & destination,
        bool overwrite, std::filesystem::file_type type);
    bool GlobMatch(char const * str, char const * pattern);
    bool ReadProperties(std::filesystem::directory_entry const & entry, FileProperties & properties);
}
