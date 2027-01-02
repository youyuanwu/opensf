#pragma once

#include "KtlNativeFile.h"
#include <new>
#include <utility>

import opensf.ktl.file_status;

namespace ktl::file
{
    inline ktl::StatusCode path_status(opensf::utf16::view input, std::filesystem::path& output)
    {
        try
        {
            auto path = native_path(input);
            if (!path) { return ktl::status::object_path_invalid; }
            output = std::move(*path);
            return ktl::status::success;
        }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    }
}
