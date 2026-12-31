//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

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

static StringLiteral const TraceType("ComStatefulGuestServiceTypeFactory");

ComStatefulGuestServiceTypeFactory::ComStatefulGuestServiceTypeFactory(
    IGuestServiceTypeHost & typeHost)
    : typeHost_(typeHost)
{
    traceId_ = wformatString("{0}", static_cast<void*>(this));

    WriteNoise(TraceType, traceId_, "ctor");
}

ComStatefulGuestServiceTypeFactory::~ComStatefulGuestServiceTypeFactory()
{
    WriteNoise(TraceType, traceId_, "dtor");
}

SfResult ComStatefulGuestServiceTypeFactory::CreateReplica(
    /* [in] */ wchar_t const * serviceTypeName,
    /* [in] */ FABRIC_URI serviceName,
    /* [in] */ Win32ULong,
    /* [size_is][in] */ std::uint8_t const *,
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ FABRIC_REPLICA_ID replicaId,
    /* [retval][out] */ IFabricStatefulServiceReplica **serviceReplica)
{
    wstring serviceTypeStr(serviceTypeName);
    wstring serviceNameStr(serviceName);
    Guid partitionIdGuid(partitionId);

    WriteNoise(
        TraceType, 
        traceId_, 
        "CreateInstance: ServiceType={0}, ServiceName={1}, PartitionId={2}, ReplicaId={3}",
        serviceTypeStr,
        serviceNameStr,
        partitionIdGuid,
        replicaId);

    auto comServiceReplica = 
        make_com<ComGuestServiceReplica, IFabricStatefulServiceReplica>(
            typeHost_,
            serviceNameStr,
            serviceTypeStr,
            partitionIdGuid,
            replicaId);

    *serviceReplica = comServiceReplica.DetachNoRelease();
    
    return HResultValues::Success;
}

ComPointer<IFabricStatefulServiceFactory> Hosting2::CreateStatefulGuestServiceFactory(IGuestServiceTypeHost & host)
{
    return make_com<ComStatefulGuestServiceTypeFactory, IFabricStatefulServiceFactory>(host);
}
