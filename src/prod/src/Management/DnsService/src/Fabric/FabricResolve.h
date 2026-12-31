// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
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
            /* [out] */ FabricResolve::SPtr& spResolveOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const KString::SPtr& spServiceName,
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const IFabricData::SPtr& spData,
            /* [in] */ const IDnsCache::SPtr& spCache,
            /* [in] */ IFabricServiceManagementClient* pFabricServiceClient,
            /* [in] */ IFabricPropertyManagementClient* pFabricPropertyClient
        );

    private:
        FabricResolve(
            /* [in] */ const KString::SPtr& spServiceName,
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const IFabricData::SPtr& spData,
            /* [in] */ const IDnsCache::SPtr& spCache,
            /* [in] */ IFabricServiceManagementClient* pFabricServiceClient,
            /* [in] */ IFabricPropertyManagementClient* pFabricPropertyClient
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
            /* [in] */ KAsyncContextBase* const parent
        ) override;

        virtual void CloseAsync() override;

        virtual IFabricResolveOp::SPtr CreateResolveOp(
            /* [in] */ std::uint32_t fabricQueryTimeoutInSeconds,
            /* [in] */ const KString::SPtr& spStrPartitionPrefix,
            /* [in] */ const KString::SPtr& spStrPartitionSuffix,
            /* [in] */ bool fIsPartitionedQueryEnabled
        ) const override;

        virtual void NotifyServiceChanged(
            /* [in] */ KString& serviceName,
            /* [in] */ bool fServiceDeleted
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
