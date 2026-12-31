// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/FormatHandler.h"
#include "Common/Guid.h"
#include "Common/Win32Types.h"

module opensf.hosting.guest;

import std;
import opensf.common.tracing;
import opensf.fabrictypes;

using namespace std;
using namespace Common;
using namespace Hosting2;

static StringLiteral const TraceType("ComStatelessGuestServiceTypeFactory");

ComStatelessGuestServiceTypeFactory::ComStatelessGuestServiceTypeFactory(
    IGuestServiceTypeHost & typeHost)
    : typeHost_(typeHost)
{
    traceId_ = wformatString("{0}", static_cast<void*>(this));

    WriteNoise(TraceType, traceId_, "ctor");
}

ComStatelessGuestServiceTypeFactory::~ComStatelessGuestServiceTypeFactory()
{
    WriteNoise(TraceType, traceId_, "dtor");
}

SfResult ComStatelessGuestServiceTypeFactory::CreateInstance(
    /* [in] */ wchar_t const * serviceType,
    /* [in] */ FABRIC_URI serviceName,
    /* [in] */ Win32ULong,
    /* [size_is][in] */ std::uint8_t const *,
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ FABRIC_INSTANCE_ID instanceId,
    /* [retval][out] */ IFabricStatelessServiceInstance **serviceInstance)
{
    wstring serviceTypeStr(serviceType);
    wstring serviceNameStr(serviceName);
    Guid partitionIdGuid(partitionId);

    WriteNoise(
        TraceType, 
        traceId_, 
        "CreateInstance: ServiceType={0}, ServiceName={1}, PartitionId={2}, InstanceId={3}",
        serviceTypeStr,
        serviceNameStr,
        partitionIdGuid,
        instanceId);

    auto comServiceInstance = 
        make_com<ComGuestServiceInstance, IFabricStatelessServiceInstance>(
            typeHost_,
            serviceNameStr,
            serviceTypeStr,
            partitionIdGuid,
            instanceId);

    *serviceInstance = comServiceInstance.DetachNoRelease();
    
    return HResultValues::Success;
}

ComPointer<IFabricStatelessServiceFactory> Hosting2::CreateStatelessGuestServiceFactory(IGuestServiceTypeHost & host)
{
    return make_com<ComStatelessGuestServiceTypeFactory, IFabricStatelessServiceFactory>(host);
}
