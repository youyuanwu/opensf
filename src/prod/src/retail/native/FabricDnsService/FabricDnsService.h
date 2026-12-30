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
            /* [out] */ FabricDnsService::SPtr& spService,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ LPCWSTR serviceTypeName,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in][size_is(initializationDataLength)] */ const byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId
            );

    private:
        FabricDnsService(
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ LPCWSTR serviceTypeName,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in][size_is(initializationDataLength)] */ const byte* initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId
            );

    public:
        // IFabricStatelessServiceInstance Impl.
        virtual HRESULT BeginOpen(
            /* [in] */ IFabricStatelessServicePartition* partition,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            ) override;

        virtual HRESULT EndOpen(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricStringResult** serviceAddress
            ) override;

        virtual HRESULT BeginClose(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            ) override;

        virtual HRESULT EndClose(
            /* [in] */ IFabricAsyncOperationContext* context
            ) override;

        virtual void Abort(void) override;

    public:
        // IFabricServiceNotificationEventHandler Impl.
        virtual HRESULT OnNotification(
            /* [in] */ IFabricServiceNotification*
        ) override;

    private:
        void OnCloseCompleted(
            /* [in] */ NTSTATUS status
        );

        void LoadConfig(
            /* [out] */ DnsServiceParams& params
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
