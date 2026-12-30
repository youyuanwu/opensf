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
            FabricDnsServiceFactory::SPtr& spFactory,
            KAllocator& allocator,
            IDnsTracer& tracer
            );

    private:
        FabricDnsServiceFactory(
            IDnsTracer& tracer
        );

    public:
        virtual HRESULT CreateInstance(
            LPCWSTR serviceTypeName,
            FABRIC_URI serviceName,
            ULONG initializationDataLength,
            const byte* initializationData,
            FABRIC_PARTITION_ID partitionId,
            FABRIC_INSTANCE_ID instanceId,
            IFabricStatelessServiceInstance** serviceInstance
            ) override;

    private:
        IDnsTracer& _tracer;
    };
}
