// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace DNS
{
    using ::_delete;

    class FabricResolve :
        public KAsyncContextBase,
        public IFabricResolve
    {
        K_FORCE_SHARED(FabricResolve);
        K_SHARED_INTERFACE_IMP(IFabricResolve);

    public:
        static void Create(
            FabricResolve::SPtr& spResolveOp,
            KAllocator& allocator,
            const KString::SPtr& spServiceName,
            const IDnsTracer::SPtr& spTracer,
            const IFabricData::SPtr& spData,
            const IDnsCache::SPtr& spCache,
            IFabricServiceManagementClient* pFabricServiceClient,
            IFabricPropertyManagementClient* pFabricPropertyClient
        );

    private:
        FabricResolve(
            const KString::SPtr& spServiceName,
            const IDnsTracer::SPtr& spTracer,
            const IFabricData::SPtr& spData,
            const IDnsCache::SPtr& spCache,
            IFabricServiceManagementClient* pFabricServiceClient,
            IFabricPropertyManagementClient* pFabricPropertyClient
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCompleted() override;
        virtual void OnReuse() override;
        virtual void OnCancel() override;

    public:
        // IFabricResolve Impl.
        virtual void Open(
            KAsyncContextBase* const parent
        ) override;

        virtual void CloseAsync() override;

        virtual IFabricResolveOp::SPtr CreateResolveOp(
            ULONG fabricQueryTimeoutInSeconds,
            const KString::SPtr& spStrPartitionPrefix,
            const KString::SPtr& spStrPartitionSuffix,
            bool fIsPartitionedQueryEnabled
        ) const override;

        virtual void NotifyServiceChanged(
            KString& serviceName,
            bool fServiceDeleted
        ) override;

    private:
        IDnsTracer & Tracer() { return *_spTracer; }

    private:
        bool _fActive;
        std::mutex _lock;
        KString::SPtr _spServiceName;
        IDnsTracer::SPtr _spTracer;
        IFabricData::SPtr _spData;
        IDnsCache::SPtr _spCache;
        ComPointer<IFabricServiceManagementClient> _spFabricServiceClient;
        ComPointer<IFabricPropertyManagementClient> _spFabricPropertyClient;
    };
}
