// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <system_error>
#include <windows.h>

// Compatibility for Common headers and macros that cannot import opensf.os.error.
namespace microsoft
{
    extern std::error_category const & windows_error_category;
    std::error_code MakeWindowsErrorCode(LONG errc) noexcept;
    std::error_code GetLastErrorCode() noexcept;
    DWORD MakeErrorCodeIntoDword(std::error_code const & errorCode) noexcept;
}

