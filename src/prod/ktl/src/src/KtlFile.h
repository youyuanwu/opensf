#pragma once

#include "KtlNativeFile.h"
#include <ktl.h>
#include <palerr.h>

namespace ktl::file
{
    inline NTSTATUS path_status(opensf::utf16::view input, std::filesystem::path& output)
    {
        try
        {
            auto path = native_path(input);
            if (!path) { return STATUS_OBJECT_PATH_INVALID; }
            output = std::move(*path);
            return STATUS_SUCCESS;
        }
        catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
    }
}
