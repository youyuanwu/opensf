// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    class FabricDnsServiceFactory :
        public KShared<FabricDnsServiceFactory>,
        public IFabricStatelessServiceFactory
    {
        K_FORCE_SHARED(FabricDnsServiceFactory);

        K_BEGIN_COM_INTERFACE_LIST(FabricDnsServiceFactory)
            K_COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatelessServiceFactory)
            K_COM_INTERFACE_ITEM(IID_IFabricStatelessServiceFactory, IFabricStatelessServiceFactory)
        K_END_COM_INTERFACE_LIST()

    public:
        static void Create(
            /* [out] */ FabricDnsServiceFactory::SPtr& spFactory,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer
            );

    private:
        FabricDnsServiceFactory(
            /* [in] */ IDnsTracer& tracer
        );

    public:
        virtual HRESULT CreateInstance(
            /* [in] */ LPCWSTR serviceTypeName,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in][size_is(initializationDataLength)] */ const byte* initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_INSTANCE_ID instanceId,
            /* [out] */ IFabricStatelessServiceInstance** serviceInstance
            ) override;

    private:
        IDnsTracer& _tracer;
    };
}
