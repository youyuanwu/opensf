// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/ErrorCode.h"
#include "Common/StringLiteral.h"

namespace Common
{
    class ComUtility
    {
    public:
        static ErrorCode CheckMTA();
        static void ClearErrorInfo();

        static SfResult OnPublicApiReturn(SfResult hr);
        static SfResult OnPublicApiReturn(SfResult hr, std::wstring && description);
        static SfResult OnPublicApiReturn(Common::ErrorCode const & error);
        static SfResult OnPublicApiReturn(Common::ErrorCode && error);
    private:
        static Common::StringLiteral const ComUtilitySource;

        static bool Initialize();
    };
}
