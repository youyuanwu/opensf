// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessHandle.h"
#include "Common/ProcessUtility.h"
#include <memory>
#include "Common/ErrorCodeValue.h"
#include "Common/HandleBase.h"
#include "Common/Utility.h"

using namespace std;
using namespace Common;

ProcessHandle::ProcessHandle(NativeHandle hValue, bool autoTerminate)
    : HandleBase(hValue), autoTerminate_(autoTerminate)
{
}

ProcessHandle::~ProcessHandle()
{
    Cleanup(Value, autoTerminate_);
}

ProcessHandleSPtr ProcessHandle::CreateSPtr(NativeHandle hValue, bool autoTerminate)
{
    try
    {
        return std::make_shared<ProcessHandle>(hValue, autoTerminate);
    }
    catch(...)
    {
        Cleanup(hValue, autoTerminate);
        throw;
    }
}

ProcessHandleUPtr ProcessHandle::CreateUPtr(NativeHandle hValue, bool autoTerminate)
{
    try
    {
        return make_unique<ProcessHandle>(hValue, autoTerminate);
    }
    catch(...)
    {
        Cleanup(hValue, autoTerminate);
        throw;
    }
}

void ProcessHandle::Cleanup(NativeHandle hValue, bool autoTerminate)
{
    if (autoTerminate)
    {
        ProcessUtility::TerminateProcess(hValue);
    }
#if !defined(PLATFORM_UNIX)
    ::CloseHandle(hValue);
#endif
}
