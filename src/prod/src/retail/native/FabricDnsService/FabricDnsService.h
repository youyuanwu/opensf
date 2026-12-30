// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    //
    // Forward decl.
    //
    class FabricAsyncOperationContext;

    class FabricDnsService :
        public KShared<FabricDnsService>,
        public IFabricStatelessServiceInstance,
        public IFabricServiceNotificationEventHandler
    {
        K_FORCE_SHARED(FabricDnsService);

        K_BEGIN_COM_INTERFACE_LIST(FabricDnsService)
            K_COM_INTERFACE_ITEM(__uuidof(IUnknown), IFabricStatelessServiceInstance)
            K_COM_INTERFACE_ITEM(IID_IFabricStatelessServiceInstance, IFabricStatelessServiceInstance)
            K_COM_INTERFACE_ITEM(IID_IFabricServiceNotificationEventHandler, IFabricServiceNotificationEventHandler)
        K_END_COM_INTERFACE_LIST()

    public:
        static void Create(
            FabricDnsService::SPtr& spService,
            KAllocator& allocator,
            IDnsTracer& tracer,
            LPCWSTR serviceTypeName,
            FABRIC_URI serviceName,
            ULONG initializationDataLength,
            const byte *initializationData,
            FABRIC_PARTITION_ID partitionId,
            FABRIC_REPLICA_ID replicaId
            );

    private:
        FabricDnsService(
            IDnsTracer& tracer,
            LPCWSTR serviceTypeName,
            FABRIC_URI serviceName,
            ULONG initializationDataLength,
            const byte* initializationData,
            FABRIC_PARTITION_ID partitionId,
            FABRIC_REPLICA_ID replicaId
            );

    public:
        // IFabricStatelessServiceInstance Impl.
        virtual HRESULT BeginOpen(
            IFabricStatelessServicePartition* partition,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            ) override;

        virtual HRESULT EndOpen(
            IFabricAsyncOperationContext* context,
            IFabricStringResult** serviceAddress
            ) override;

        virtual HRESULT BeginClose(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            ) override;

        virtual HRESULT EndClose(
            IFabricAsyncOperationContext* context
            ) override;

        virtual void Abort(void) override;

    public:
        // IFabricServiceNotificationEventHandler Impl.
        virtual HRESULT OnNotification(
            IFabricServiceNotification*
        ) override;

    private:
        void OnCloseCompleted(
            NTSTATUS status
        );

        void LoadConfig(
            DnsServiceParams& params
        );

        bool RegisterServiceNotifications();
        void UnegisterServiceNotifications();

    private:
        IDnsTracer& _tracer;
        KString::SPtr _spServiceName;
        DnsServiceParams _params;
        IDnsService::SPtr _spService;
        IFabricResolve::SPtr _spFabricResolve;
        ComPointer<IFabricStatelessServicePartition2> _spFabricHealth;
        ComPointer<IFabricServiceManagementClient4> _spServiceManagementClient;

        FabricAsyncOperationContext::SPtr _spOpenOperationContext;
        FabricAsyncOperationContext::SPtr _spCloseOperationContext;

        LONGLONG _filterId;
        KEvent _closeCompletedEvent;
    };
}
