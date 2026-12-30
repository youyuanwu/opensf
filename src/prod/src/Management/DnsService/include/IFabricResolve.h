// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "IDnsTracer.h"
#include "IDnsCache.h"

namespace DNS
{
    typedef KDelegate<void(
        IDnsRecord& question,
        KArray<KString::SPtr>&)> FabricResolveCompletedCallback;

    struct IFabricResolveOp
    {
        K_SHARED_INTERFACE(IFabricResolveOp);

    public:
        virtual void StartResolve(
            KAsyncContextBase* const parent,
            KStringView& activityId,
            IDnsRecord& question,
            FabricResolveCompletedCallback callback
        ) = 0;

        virtual void CancelResolve() = 0;
    };

    struct IFabricResolve
    {
        K_SHARED_INTERFACE(IFabricResolve);

    public:
        virtual void Open(
            KAsyncContextBase* const parent
        ) = 0;

        virtual void CloseAsync() = 0;

        virtual IFabricResolveOp::SPtr CreateResolveOp(
            ULONG fabricQueryTimeoutInSeconds,
            const KString::SPtr& spStrPartitionPrefix,
            const KString::SPtr& spStrPartitionSuffix,
            bool fIsPartitionedQueryEnabled
        ) const = 0;

        virtual void NotifyServiceChanged(
            KString& serviceName,
            bool fServiceDeleted
        ) = 0;
    };

    struct IFabricData
    {
        K_SHARED_INTERFACE(IFabricData);

    public:
        virtual bool DeserializeServiceEndpoints(
            IFabricResolvedServicePartitionResult&,
            KArray<KString::SPtr>&
        ) const = 0;

        virtual bool DeserializePropertyValue(
            IFabricPropertyValueResult&,
            KString::SPtr&
        ) const = 0;
    };

    void CreateFabricResolve(
        IFabricResolve::SPtr& spResolve,
        KAllocator& allocator,
        const KString::SPtr& spServiceName,
        const IDnsTracer::SPtr& spTracer,
        const IFabricData::SPtr& spData,
        const IDnsCache::SPtr& spCache,
        IFabricServiceManagementClient* pFabricServiceClient,
        IFabricPropertyManagementClient* pFabricPropertyClient
    );
}
