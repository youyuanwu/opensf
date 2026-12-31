#pragma once

#include <cstdint>
#include <string>
#include "Common/DateTime.h"

namespace Common
{
    namespace FileAttributes { enum Enum : std::uint32_t; }

    struct FileProperties
    {
        std::wstring name;
        FileAttributes::Enum attributes{};
        std::uint64_t size{};
        DateTime creationTime;
        DateTime lastAccessTime;
        DateTime lastWriteTime;
    };
}
