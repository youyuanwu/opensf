// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Hosting2/GuestServiceTypes.h"
#include "Hosting2/ComGuestServiceInstance.h"

module opensf.hosting.guest;

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Hosting2;

namespace Hosting2
{
    class ComStatelessGuestServiceTypeFactory :
        public IFabricStatelessServiceFactory,
        protected Common::ComUnknownBase,
        Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ComStatelessGuestServiceTypeFactory)

        COM_INTERFACE_LIST1(
            ComStatelessGuestServiceTypeFactory,
            IID_IFabricStatelessServiceFactory,
            IFabricStatelessServiceFactory)

    public:
        ComStatelessGuestServiceTypeFactory(IGuestServiceTypeHost & typeHost);

        virtual ~ComStatelessGuestServiceTypeFactory();

        HRESULT STDMETHODCALLTYPE CreateInstance(
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [size_is][in] */ const ::byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_INSTANCE_ID instanceId,
            /* [retval][out] */ IFabricStatelessServiceInstance **serviceInstance) override;

    private:
        std::wstring traceId_;
        IGuestServiceTypeHost & typeHost_;
    };
}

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

HRESULT ComStatelessGuestServiceTypeFactory::CreateInstance( 
    /* [in] */ LPCWSTR serviceType,
    /* [in] */ FABRIC_URI serviceName,
    /* [in] */ ULONG initializationDataLength,
    /* [size_is][in] */ const ::byte *initializationData,
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ FABRIC_INSTANCE_ID instanceId,
    /* [retval][out] */ IFabricStatelessServiceInstance **serviceInstance)
{
    UNREFERENCED_PARAMETER(initializationDataLength);
    UNREFERENCED_PARAMETER(initializationData);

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
    
    return S_OK;
}

ComPointer<IFabricStatelessServiceFactory> Hosting2::CreateStatelessGuestServiceFactory(IGuestServiceTypeHost & host)
{
    return make_com<ComStatelessGuestServiceTypeFactory, IFabricStatelessServiceFactory>(host);
}
