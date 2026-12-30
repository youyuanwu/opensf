// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RuntimeTypes.h"

import std;
import opensf.common.tracing;

using namespace TxnReplicator;
using namespace Data::Utilities;

extern "C" HRESULT StateProvider_GetInfo(
    /* [in] */ StateProviderHandle stateProviderHandle,
    /* [in] */ LPCWSTR lang,
    /* [in][out] */ StateProvider_Info* stateProvider_Info)
{
    NTSTATUS status;

    if (lang == nullptr)
        return Common::HResultValues::InvalidArgument;
    if (stateProviderHandle == nullptr)
        return Common::HResultValues::InvalidArgument;
    if (stateProvider_Info == nullptr)
        return Common::HResultValues::InvalidArgument;

    if (stateProvider_Info->Size < opensf::data::StateProviderInfoV1Size)
        return Common::HResultValues::InvalidArgument;

    IStateProvider2* stateProviderPtr = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    Data::Interop::StateProviderInfo stateProviderInfo;

    status = Data::Interop::StateProviderInfo::FromStateProvider(stateProviderPtr, lang, stateProviderInfo);
    if (!ktl::status::succeeded(status))
        return StatusConverter::ToHResult(status);

    status = stateProviderInfo.ToPublicApi(*stateProvider_Info);
    return StatusConverter::ToHResult(status);
}

extern "C" void StateProvider_AddRef(
    /* [in] */ StateProviderHandle stateProviderHandle)
{
    IStateProvider2* stateProvider = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    IStateProvider2::SPtr stateProviderSPtr(stateProvider);
    stateProviderSPtr.Detach();
}

extern "C" void StateProvider_Release(
    /* [in] */ StateProviderHandle stateProviderHandle)
{
    IStateProvider2* stateProvider = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    IStateProvider2::SPtr stateProviderSPtr;
    stateProviderSPtr.Attach(stateProvider);
}
