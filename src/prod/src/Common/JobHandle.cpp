// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JobHandle.h"
#include <memory>
#include "Common/HandleBase.h"
#include "Common/Utility.h"

using namespace std;
using namespace Common;

JobHandle::JobHandle(NativeHandle hValue, bool autoTerminate)
    : HandleBase(hValue), autoTerminate_(autoTerminate)
{
}

JobHandle::~JobHandle()
{
    Cleanup(Value, autoTerminate_);
}

JobHandleSPtr JobHandle::CreateSPtr(NativeHandle hValue, bool autoTerminate)
{
    try
    {
        return std::make_shared<JobHandle>(hValue, autoTerminate);
    }
    catch(...)
    {
        Cleanup(hValue, autoTerminate);
        throw;
    }
}

JobHandleUPtr JobHandle::CreateUPtr(NativeHandle hValue, bool autoTerminate)
{
    try
    {
        return make_unique<JobHandle>(hValue, autoTerminate);
    }
    catch(...)
    {
        Cleanup(hValue, autoTerminate);
        throw;
    }
}

void JobHandle::Cleanup(NativeHandle hValue, bool autoTerminate)
{
#if !defined(PLATFORM_UNIX)
    if (autoTerminate)
    {
        ::TerminateJobObject(hValue, 1);
    }
    ::CloseHandle(hValue);
#endif
}
