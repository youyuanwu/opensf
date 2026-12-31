// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsHostTypes.h"
#include "FabricDnsService.h"
#include "FabricDnsServiceFactory.h"
#include "Common/ProcessTerminationService.h"
#include "FabricTracer.h"
#include "Constants.h"

import std;

using namespace DNS;

IDnsTracer* g_pTracer = nullptr;

std::uint8_t FailFastHandler(
    /* [in] */ LPCSTR condition,
    /* [in] */ LPCSTR file,
    /* [in] */ std::uint32_t line
)
{
    (void)condition;

    g_pTracer->Trace(DnsTraceLevel_Error, 
        "DNS FailFastHandler condition {0} line {1}:{2}",
        KMemRef(static_cast<std::uint32_t>(0), (PVOID)condition),
        KMemRef(static_cast<std::uint32_t>(0), (PVOID)file),
        line);

    Common::ProcessTerminationService::ExitWithCode(1);
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    KtlSystem* pKtlSystem = &Common::GetSFDefaultKtlSystem();
    if (pKtlSystem == nullptr)
    {
        return 1;
    }

    KAllocator& allocator = pKtlSystem->NonPagedAllocator();

    FabricTracer::SPtr spTracer;
    FabricTracer::Create(/*out*/spTracer, allocator);

    g_pTracer = spTracer.RawPtr();

    KInvariantCalloutType callout = FailFastHandler;
    SetKInvariantCallout(callout);

    FabricDnsServiceFactory::SPtr spFactory;
    FabricDnsServiceFactory::Create(/*out*/spFactory, allocator, *spTracer);

    IFabricRuntime* pRuntime;
    HRESULT hr = FabricCreateRuntime(IID_IFabricRuntime, /*out*/(void**)(&pRuntime));
    if (hr != S_OK)
    {
        g_pTracer->Trace(DnsTraceLevel_Error, "Failed to create FabricRuntime, error 0x{0}", hr);
        KInvariant(false);
    }

    DNS::ComPointer<IFabricRuntime> spFabricRuntime;
    spFabricRuntime.Attach(pRuntime);

    hr = spFabricRuntime->RegisterStatelessServiceFactory(DnsServiceTypeName, spFactory.RawPtr());
    if (hr != S_OK)
    {
        g_pTracer->Trace(DnsTraceLevel_Error, "Failed to register DnsService with FabricRuntime, error 0x{0}", hr);
        KInvariant(false);
    }

    for (;;)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
