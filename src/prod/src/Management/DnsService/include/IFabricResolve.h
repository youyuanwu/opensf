// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "IDnsTracer.h"
#include "IDnsCache.h"

namespace DNS
{
    typedef KDelegate<void(
        /* [in] */ IDnsRecord& question,
        /* [in] */ KArray<KString::SPtr>&)> FabricResolveCompletedCallback;

    struct IFabricResolveOp
    {
        K_SHARED_INTERFACE(IFabricResolveOp);

    public:
        virtual void StartResolve(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KStringView& activityId,
            /* [in] */ IDnsRecord& question,
            /* [in] */ FabricResolveCompletedCallback callback
        ) = 0;

        virtual void CancelResolve() = 0;
    };

    struct IFabricResolve
    {
        K_SHARED_INTERFACE(IFabricResolve);

    public:
        virtual void Open(
            /* [in] */ KAsyncContextBase* const parent
        ) = 0;

        virtual void CloseAsync() = 0;

        virtual IFabricResolveOp::SPtr CreateResolveOp(
            /* [in] */ std::uint32_t fabricQueryTimeoutInSeconds,
            /* [in] */ const KString::SPtr& spStrPartitionPrefix,
            /* [in] */ const KString::SPtr& spStrPartitionSuffix,
            /* [in] */ bool fIsPartitionedQueryEnabled
        ) const = 0;

        virtual void NotifyServiceChanged(
            /* [in] */ KString& serviceName,
            /* [in] */ bool fServiceDeleted
        ) = 0;
    };

    struct IFabricData
    {
        K_SHARED_INTERFACE(IFabricData);

    public:
        virtual bool DeserializeServiceEndpoints(
            /* [in] */ IFabricResolvedServicePartitionResult&,
            /* [out] */ KArray<KString::SPtr>&
        ) const = 0;

        virtual bool DeserializePropertyValue(
            /* [in] */ IFabricPropertyValueResult&,
            /* [out] */ KString::SPtr&
        ) const = 0;
    };

    void CreateFabricResolve(
        /* [out] */ IFabricResolve::SPtr& spResolve,
        /* [in] */ KAllocator& allocator,
        /* [in] */ const KString::SPtr& spServiceName,
        /* [in] */ const IDnsTracer::SPtr& spTracer,
        /* [in] */ const IFabricData::SPtr& spData,
        /* [in] */ const IDnsCache::SPtr& spCache,
        /* [in] */ IFabricServiceManagementClient* pFabricServiceClient,
        /* [in] */ IFabricPropertyManagementClient* pFabricPropertyClient
    );
}
