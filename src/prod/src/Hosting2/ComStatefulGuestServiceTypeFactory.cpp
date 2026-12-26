//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

module;

#include "Hosting2/GuestServiceTypes.h"
#include "Hosting2/ComDummyReplicator.h"
#include "Hosting2/ComGuestServiceReplica.h"

module opensf.hosting.guest;

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Hosting2;

namespace Hosting2
{
    class ComStatefulGuestServiceTypeFactory :
        public IFabricStatefulServiceFactory,
        protected Common::ComUnknownBase,
        Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ComStatefulGuestServiceTypeFactory)

        COM_INTERFACE_LIST1(
            ComStatefulGuestServiceTypeFactory,
            IID_IFabricStatefulServiceFactory,
            IFabricStatefulServiceFactory)

    public:
        ComStatefulGuestServiceTypeFactory(IGuestServiceTypeHost & typeHost);

        virtual ~ComStatefulGuestServiceTypeFactory();

        HRESULT STDMETHODCALLTYPE CreateReplica(
            /* [in] */ LPCWSTR serviceTypeName,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [size_is][in] */ const ::byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [retval][out] */ IFabricStatefulServiceReplica **serviceReplica) override;

    private:
        std::wstring traceId_;
        IGuestServiceTypeHost & typeHost_;
    };
}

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

HRESULT ComStatefulGuestServiceTypeFactory::CreateReplica(
    /* [in] */ LPCWSTR serviceTypeName,
    /* [in] */ FABRIC_URI serviceName,
    /* [in] */ ULONG initializationDataLength,
    /* [size_is][in] */ const ::byte *initializationData,
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ FABRIC_REPLICA_ID replicaId,
    /* [retval][out] */ IFabricStatefulServiceReplica **serviceReplica)
{
    UNREFERENCED_PARAMETER(initializationDataLength);
    UNREFERENCED_PARAMETER(initializationData);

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
    
    return S_OK;
}

ComPointer<IFabricStatefulServiceFactory> Hosting2::CreateStatefulGuestServiceFactory(IGuestServiceTypeHost & host)
{
    return make_com<ComStatefulGuestServiceTypeFactory, IFabricStatefulServiceFactory>(host);
}
