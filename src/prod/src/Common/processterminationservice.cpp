// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessTerminationService.h"
#include <cstdlib>
#include <mutex>
#include <memory>
#include <string>
#include <ktl.h>
#include "Common/ErrorCodeValue.h"
#include "Common/GeneralEventSource.h"

using namespace std;
using namespace Common;

ProcessTerminationService::ProcessTerminationService()
{
}

ProcessTerminationService::ProcessTerminationService(ExitProcessHandler const & overrideFunc)
    : exitProcessOverride_(overrideFunc)
{
}

shared_ptr<ProcessTerminationService> ProcessTerminationService::Create()
{
    return make_shared<ProcessTerminationService>();
}

void ProcessTerminationService::ExitProcess(std::wstring const & reason)
{
    if (exitProcessOverride_ != nullptr)
    {
        exitProcessOverride_(reason);
    }
    else
    {
        GeneralEventSource eventSource;
        eventSource.ExitProcess(reason);
        ExitWithCode(ErrorCodeValue::ProcessAborted & 0x0000FFFF);
    }
}

void ProcessTerminationService::ExitWithCode(int code)
{
#if defined(PLATFORM_UNIX)
    // Concurrent callers must not both run the process exit handlers.
    static std::once_flag exiting;
    std::call_once(exiting, [code] { std::exit(code); });
    std::terminate();
#else
    ::ExitProcess(code);
#endif
}
