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
    /* [out] */ FabricDnsServiceFactory::SPtr& spFactory,
    /* [in] */ KAllocator& allocator,
    /* [in] */ IDnsTracer& tracer
    )
{
    spFactory = _new(TAG, allocator) FabricDnsServiceFactory(tracer);
    KInvariant(spFactory != nullptr);
}

FabricDnsServiceFactory::FabricDnsServiceFactory(
    /* [in] */ IDnsTracer& tracer
    ) : _tracer(tracer)
{
}

FabricDnsServiceFactory::~FabricDnsServiceFactory()
{
}

HRESULT FabricDnsServiceFactory::CreateInstance(
    /* [in] */ LPCWSTR serviceTypeName,
    /* [in] */ FABRIC_URI serviceName,
    /* [in] */ ULONG initializationDataLength,
    /* [in][size_is(initializationDataLength)] */ const byte* initializationData,
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ FABRIC_INSTANCE_ID instanceId,
    /* [out] */ IFabricStatelessServiceInstance** serviceInstance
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
