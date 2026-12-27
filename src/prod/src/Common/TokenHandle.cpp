// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TokenHandle.h"
#include <windows.h>
#include "Common/ErrorCode.h"
#include "Common/HandleBase.h"
#include "Common/TraceTaskCodes.h"
#include "Common/Utility.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;

TokenHandle::TokenHandle(HANDLE hValue)
    : HandleBase(hValue)
{
}

TokenHandle::~TokenHandle()
{
    Cleanup(Value);
}

TokenHandleSPtr TokenHandle::CreateSPtr(HANDLE hValue)
{
    try
    {
        return std::make_shared<TokenHandle>(hValue);
    }
    catch(...)
    {
        Cleanup(hValue);
        throw;
    }
}

TokenHandleUPtr TokenHandle::CreateUPtr(HANDLE hValue)
{
    try
    {
        return make_unique<TokenHandle>(hValue);
    }
    catch(...)
    {
        Cleanup(hValue);
        throw;
    }
}

void TokenHandle::Cleanup(HANDLE hValue)
{
#if !defined(PLATFORM_UNIX)
    auto success = ::CloseHandle(hValue);
    if (success == 0)
    {
        Common::TraceWarning(
            Common::TraceTaskCodes::Common,
            "TokenHandle",
            "CloseHandle failed: ErrorCode={0}",
            Common::ErrorCode::FromWin32Error());
    }
#endif
}
