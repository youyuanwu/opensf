// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "OperationCallback.h"

namespace DNS
{
    using ::_delete;

    class FabricResolveOp :
        public StateMachineBase,
        public IFabricResolveOp
    {
        K_FORCE_SHARED(FabricResolveOp);
        K_SHARED_INTERFACE_IMP(IFabricResolveOp);

        BEGIN_STATEMACHINE_DEFINITION
            DECLARE_STATES_14(CacheResolve, IsUnknownDnsName, IsFabricName, \
                GetServiceDescription, GetServiceDescriptionSucceeded, GetServiceDescriptionFailed, \
                MapDnsNameToFabricName, MapDnsNameToFabricNameSucceeded, MapDnsNameToFabricNameFailed, \
                ResolveFabricName, ResolveFabricNameSucceeded, ResolveFabricNameFailed, \
                FabricResolveSucceeded, FabricResolveFailed)
            BEGIN_TRANSITIONS
                TRANSITION(Start, IsFabricName)
                TRANSITION_BOOL(IsFabricName, GetServiceDescription, CacheResolve)
                TRANSITION_BOOL(CacheResolve, GetServiceDescription, IsUnknownDnsName)
                TRANSITION_BOOL(IsUnknownDnsName, MapDnsNameToFabricName, FabricResolveFailed)
                TRANSITION_BOOL(MapDnsNameToFabricName, MapDnsNameToFabricNameSucceeded, MapDnsNameToFabricNameFailed)
                TRANSITION(MapDnsNameToFabricNameSucceeded, GetServiceDescription)
                TRANSITION_BOOL(GetServiceDescription, GetServiceDescriptionSucceeded, GetServiceDescriptionFailed)
                TRANSITION(GetServiceDescriptionSucceeded, ResolveFabricName)
                TRANSITION(GetServiceDescriptionFailed, FabricResolveFailed)
                TRANSITION(MapDnsNameToFabricNameFailed, FabricResolveFailed)
                TRANSITION_BOOL(ResolveFabricName, ResolveFabricNameSucceeded, ResolveFabricNameFailed)
                TRANSITION(ResolveFabricNameSucceeded, FabricResolveSucceeded)
                TRANSITION(ResolveFabricNameFailed, FabricResolveFailed)
                TRANSITION(FabricResolveSucceeded, End)
                TRANSITION(FabricResolveFailed, End)
            END_TRANSITIONS
        END_STATEMACHINE_DEFINITION

        virtual void OnBeforeStateChange(
            /* [in] */ LPCWSTR fromState,
            /* [in] */ LPCWSTR toState
            ) override;

    public:
        static void Create(
            /* [out] */ FabricResolveOp::SPtr& spResolveOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ KString& serviceName,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IFabricData& data,
            /* [in] */ IDnsCache& cache,
            /* [in] */ IFabricServiceManagementClient& fabricServiceClient,
            /* [in] */ IFabricPropertyManagementClient& fabricPropertyClient,
            /* [in] */ std::uint32_t fabricQueryTimeoutInSeconds,
            /* [in] */ const KString::SPtr& spStrPartitionPrefix,
            /* [in] */ const KString::SPtr& spStrPartitionSuffix,
            /* [in] */ bool fIsPartitionedQueryEnabled
        );

    private:
        FabricResolveOp(
            /* [in] */ KString& serviceName,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IFabricData& data,
            /* [in] */ IDnsCache& cache,
            /* [in] */ IFabricServiceManagementClient& fabricServiceClient,
            /* [in] */ IFabricPropertyManagementClient& fabricPropertyClient,
            /* [in] */ std::uint32_t fabricQueryTimeoutInSeconds,
            /* [in] */ const KString::SPtr& spStrPartitionPrefix,
            /* [in] */ const KString::SPtr& spStrPartitionSuffix,
            /* [in] */ bool fIsPartitionedQueryEnabled
        );

    public:
        // IFabricResolveOp Impl.
        virtual void StartResolve(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KStringView& activityId,
            /* [in] */ IDnsRecord& record,
            /* [in] */ FabricResolveCompletedCallback callback
        ) override;

        virtual void CancelResolve() override;

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;
        using KAsyncContextBase::Cancel;

        virtual void OnStart() override;
        virtual void OnCompleted() override;
        virtual void OnCancel() override;

    private:
        void OnFabricGetServiceDescriptionCompleted(
            /* [in] */ IFabricAsyncOperationContext* pResolveContext
        );

        void OnFabricResolveCompleted(
            /* [in] */ IFabricAsyncOperationContext* pResolveContext
        );

        void OnFabricGetPropertyCompleted(
            /* [in] */ IFabricAsyncOperationContext* pResolveContext
        );

        static void ExtractPartition(
            /* [in] */ KString& strQuestion,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const KString::SPtr& spStrPartitionPrefix,
            /* [in] */ const KString::SPtr& spStrPartitionSuffix,
            /* [out] */ KString::SPtr& spStrPartition,
            /* [out] */ KString::SPtr& spStrDnsName
        );

    private:
        KString& _serviceName;
        IDnsTracer& _tracer;
        IFabricData& _data;
        IDnsCache& _cache;
        IFabricServiceManagementClient& _fabricServiceClient;
        IFabricPropertyManagementClient& _fabricPropertyClient;
        const std::uint32_t _fabricQueryTimeoutInSeconds;

        KStringView _activityId;
        IDnsRecord::SPtr _spQuestion;
        FabricResolveCompletedCallback _callback;

        KString::SPtr _spStrPartitionName;
        KString::SPtr _spStrDnsName;

        KString::SPtr _spFabricName;
        DnsNameType _nameType;
        OperationCallback::SPtr _spSync;
        ComPointer<IFabricAsyncOperationContext> _spResolveContext;
        ComPointer<IFabricAsyncOperationContext> _spServiceDescriptionContext;
        ComPointer<IInternalFabricServiceManagementClient2> _spInternalFabricServiceManagementClient2;
        KArray<KString::SPtr> _arrResults;

        KDateTime _timeGetServiceDescription;
        KDateTime _timeResolveServicePartition;
        KDateTime _timeGetProperty;

        FABRIC_SERVICE_DESCRIPTION_KIND _serviceKind;
        FABRIC_PARTITION_SCHEME _partitionKind;
        KString::SPtr _spStrPartitionPrefix;
        KString::SPtr _spStrPartitionSuffix;

        bool _fIsPartitionedQueryEnabled;
    };
}
