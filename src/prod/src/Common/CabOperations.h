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
        static int ExtractAll(/* [in] */ std::wstring const & cabPath, /* [in] */ std::wstring const & extractPath);
        static int ExtractFiltered(/* [in] */ std::wstring const & cabPath, /* [in] */ std::wstring const & extractPath, /* [in] */ std::vector<std::wstring> const & filters, /* [in] */ bool inclusive = true);
        static int ContainsFile(/* [in] */ std::wstring const & cabPath, /* [in] */ std::wstring const & checkedFile, /* [out] */ bool & found);

    private:
        class CabOperation;
        class CabIsCabOperation;
        class CabExtractAllOperation;
        class CabExtractFilteredOperation;
        class CabContainsFileOperation;
    };
}
