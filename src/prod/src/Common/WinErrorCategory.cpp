// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/WinErrorCategory.h"

import std;
import opensf.os.error;

namespace microsoft
{
    std::error_category const & windows_error_category = opensf::os::windows_error_code(0).category();

    std::error_code MakeWindowsErrorCode(LONG errc) noexcept
    {
        return opensf::os::windows_error_code(errc);
    }

    std::error_code GetLastErrorCode() noexcept
    {
        return opensf::os::last_error_code();
    }

    DWORD MakeErrorCodeIntoDword(std::error_code const & errorCode) noexcept
    {
        return errorCode.category() == windows_error_category ? static_cast<DWORD>(errorCode.value()) : ERROR_GEN_FAILURE;
    }
}

