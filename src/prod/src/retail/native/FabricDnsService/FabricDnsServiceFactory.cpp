// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsHostTypes.h"
#include "FabricDnsServiceFactory.h"
#include "FabricDnsService.h"

using namespace DNS;

/*static*/
void FabricDnsServiceFactory::Create(
    FabricDnsServiceFactory::SPtr& spFactory,
    KAllocator& allocator,
    IDnsTracer& tracer
    )
{
    spFactory = _new(TAG, allocator) FabricDnsServiceFactory(tracer);
    KInvariant(spFactory != nullptr);
}

FabricDnsServiceFactory::FabricDnsServiceFactory(
    IDnsTracer& tracer
    ) : _tracer(tracer)
{
}

FabricDnsServiceFactory::~FabricDnsServiceFactory()
{
}

HRESULT FabricDnsServiceFactory::CreateInstance(
    LPCWSTR serviceTypeName,
    FABRIC_URI serviceName,
    ULONG initializationDataLength,
    const byte* initializationData,
    FABRIC_PARTITION_ID partitionId,
    FABRIC_INSTANCE_ID instanceId,
    IFabricStatelessServiceInstance** serviceInstance
    )
{
    FabricDnsService::SPtr spService;
    FabricDnsService::Create(
        /*out*/spService,
        GetThisAllocator(),
        _tracer,
        serviceTypeName,
        serviceName,
        initializationDataLength,
        initializationData,
        partitionId,
        instanceId
    );

    *serviceInstance = spService.Detach();

    return S_OK;
}
