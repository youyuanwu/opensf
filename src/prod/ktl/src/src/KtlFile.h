#pragma once

#include <filesystem>
#include <stdexcept>
#include <ktl.h>
#include <palerr.h>

namespace ktl::file
{
    inline NTSTATUS native_path(std::wstring_view input, std::filesystem::path& output)
    {
        if (input.empty() || input.contains(L'\0')) { return STATUS_OBJECT_PATH_INVALID; }
        try
        {
            output = Utf16To8(input);
            return STATUS_SUCCESS;
        }
        catch (const std::range_error&) { return STATUS_OBJECT_PATH_INVALID; }
        catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
    }
}
