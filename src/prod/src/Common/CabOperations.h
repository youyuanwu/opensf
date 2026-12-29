// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include <vector>
#include "Common/macro.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class CabOperations :
        protected TextTraceComponent < TraceTaskCodes::Common >
    {
        using TextTraceComponent<TraceTaskCodes::Common>::WriteInfo;
        using TextTraceComponent<TraceTaskCodes::Common>::WriteError;
        DENY_COPY(CabOperations)

    public:
        static bool IsCabFile(std::wstring const & cabPath);
        static int ExtractAll(std::wstring const & cabPath, std::wstring const & extractPath);
        static int ExtractFiltered(std::wstring const & cabPath, std::wstring const & extractPath, std::vector<std::wstring> const & filters, bool inclusive = true);
        static int ContainsFile(std::wstring const & cabPath, std::wstring const & checkedFile, bool & found);

    private:
        class CabOperation;
        class CabIsCabOperation;
        class CabExtractAllOperation;
        class CabExtractFilteredOperation;
        class CabContainsFileOperation;
    };
}
