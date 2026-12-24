// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Common.h"

using namespace Common;

extern ThreadErrorMessages GlobalThreadErrorMessages;

LONG threadTestLimit = 0;

void FabricSetThreadTestLimit(LONG limit)
{
    threadTestLimit = limit;
}

HRESULT FabricSetLastErrorMessage(LPCWSTR message, DWORD * threadId)
{
    if (threadId == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    Common::DllConfig::GetConfig();
    TRY_COM_PARSE_PUBLIC_STRING(message)
    *threadId = GlobalThreadErrorMessages.SetMessage(parsed_message);
    return S_OK;
}

HRESULT FabricGetLastErrorMessage(IFabricStringResult **result)
{
    if (result == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    Common::DllConfig::GetConfig();
    auto msg = GlobalThreadErrorMessages.GetMessage();
    auto comPtr = Common::make_com<Common::ComStringResult>(msg);
    *result = comPtr.DetachNoRelease();
    return S_OK;
}

HRESULT FabricClearLastErrorMessage(DWORD threadId)
{
    Common::DllConfig::GetConfig();
    GlobalThreadErrorMessages.ClearMessage(threadId);
    return S_OK;
}

namespace
{
    void(*CrashLeasingApplicationCallback) (void) = nullptr;
}

void FabricSetCrashLeasingApplicationCallback(void (*callback))
{
    CrashLeasingApplicationCallback = (void (*) (void)) callback;
}

void FabricGetCrashLeasingApplicationCallback(void *(*callback))
{
    *callback = (void *(*)) InterlockedExchangePointer(((void *(*))&CrashLeasingApplicationCallback), nullptr);
}
