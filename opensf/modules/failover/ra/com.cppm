// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComProxyAsyncOperation.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/common/ReplicaTypes.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/ReplicaStatusQueryResult.h"
#include "ServiceModel/ReplicatorStatusQueryResult.h"
#include "Reliability/Failover/ra/FailoverUnitProxy.ConfigurationUtility.h"
#include "Reliability/Failover/ra/ComProxyReplicator.h"
#include "Reliability/Failover/ra/ComProxyStatefulService.h"
#include "Reliability/Failover/ra/ComProxyStatelessService.h"

namespace Reliability::ReconfigurationAgentComponent
{
    class ComProxyReplicator::OpenAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(OpenAsyncOperation);
    public:
        OpenAsyncOperation(
            ComProxyReplicator & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            owner_(owner),
            replicationEndpoint_()
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation, __out std::wstring & replicationEndpoint);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyReplicator & owner_;
        std::wstring replicationEndpoint_;
    };

    class ComProxyReplicator::BuildIdleReplicaAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(BuildIdleReplicaAsyncOperation);
    public:
        BuildIdleReplicaAsyncOperation(
            Reliability::ReplicaDescription const & idleReplicaDescription,
            ComProxyReplicator & owner,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyReplicator & owner_;
        Reliability::ReplicaDescription idleReplicaDescription_;
    };

    class ComProxyReplicator::CatchupReplicaSetAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(CatchupReplicaSetAsyncOperation);
    public:
        CatchupReplicaSetAsyncOperation(
            ::FABRIC_REPLICA_SET_QUORUM_MODE catchUpMode,
            ComProxyReplicator & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent);

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ::FABRIC_REPLICA_SET_QUORUM_MODE catchUpMode_;
        ComProxyReplicator & owner_;
    };

    class ComProxyReplicator::ChangeRoleAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(ChangeRoleAsyncOperation);
    public:
        ChangeRoleAsyncOperation(
            ::FABRIC_EPOCH const & epoch,
            ::FABRIC_REPLICA_ROLE newRole,
            ComProxyReplicator & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            epoch_(epoch),
            newRole_(newRole),
            owner_(owner)
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ::FABRIC_EPOCH epoch_;
        ::FABRIC_REPLICA_ROLE newRole_;
        ComProxyReplicator & owner_;
    };

    class ComProxyReplicator::CloseAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(CloseAsyncOperation);
    public:
        CloseAsyncOperation(
            ComProxyReplicator & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            owner_(owner)
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyReplicator & owner_;
    };

    class ComProxyReplicator::OnDataLossAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(OnDataLossAsyncOperation);
    public:
        OnDataLossAsyncOperation(
            ComProxyReplicator & owner,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation, __out bool & isStateChanged);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyReplicator & owner_;
        bool isStateChanged_;
    };

    class ComProxyReplicator::UpdateEpochAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(UpdateEpochAsyncOperation);
    public:
        UpdateEpochAsyncOperation(
            ComProxyReplicator & owner,
            FABRIC_EPOCH const & epoch,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent);

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        FABRIC_EPOCH epoch_;
        ComProxyReplicator & owner_;
    };

    class ComProxyStatelessService::OpenAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(OpenAsyncOperation);
    public:

        OpenAsyncOperation(
            Common::ComPointer<::IFabricStatelessServicePartition> const & partition,
            ComProxyStatelessService & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            partition_(partition),
            owner_(owner),
            serviceLocation_()
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation, __out std::wstring & serviceLocation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        Common::ComPointer<::IFabricStatelessServicePartition> partition_;
        ComProxyStatelessService & owner_;
        std::wstring serviceLocation_;
    };

    class ComProxyStatelessService::CloseAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(CloseAsyncOperation);
    public:
        CloseAsyncOperation(
            ComProxyStatelessService & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            owner_(owner)
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyStatelessService & owner_;
    };

    class ComProxyStatefulService::OpenAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(OpenAsyncOperation);
    public:
        OpenAsyncOperation(
            ::FABRIC_REPLICA_OPEN_MODE openMode,
            Common::ComPointer<::IFabricStatefulServicePartition> const & partition,
            ComProxyStatefulService & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            partition_(partition),
            owner_(owner),
            replicator_(),
            openMode_(openMode)
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation, __out ComProxyReplicatorUPtr & replication);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        Common::ComPointer<::IFabricStatefulServicePartition> partition_;
        ComProxyStatefulService & owner_;
        Common::ComPointer<::IFabricReplicator> replicator_;
        ::FABRIC_REPLICA_OPEN_MODE openMode_;
    };

    class ComProxyStatefulService::ChangeRoleAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(ChangeRoleAsyncOperation);
    public:
        ChangeRoleAsyncOperation(
            ::FABRIC_REPLICA_ROLE newRole,
            ComProxyStatefulService & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            newRole_(newRole),
            owner_(owner),
            serviceLocation_()
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation, __out std::wstring & serviceLocation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ::FABRIC_REPLICA_ROLE newRole_;
        ComProxyStatefulService & owner_;
        std::wstring serviceLocation_;
    };

    class ComProxyStatefulService::CloseAsyncOperation : public Common::ComProxyAsyncOperation
    {
        DENY_COPY(CloseAsyncOperation);
    public:
        CloseAsyncOperation(
            ComProxyStatefulService & owner,
            Common::AsyncCallback callback,
            Common::AsyncOperationSPtr const & parent) :
        Common::ComProxyAsyncOperation(callback, parent, true),
            owner_(owner)
        {
            // Empty
        }

        static Common::ErrorCode End(Common::AsyncOperationSPtr const & asyncOperation);

    protected:
        HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context);
        HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context);

    private:
        ComProxyStatefulService & owner_;
    };
}

export module opensf.failover.ra.com;

// Parse the delayed libc++ bodies used by AsyncOperation::CreateAndStart here.
template std::function<void(Common::AsyncOperationSPtr const &)>::function(Common::AsyncCallback const &);
template std::weak_ptr<Common::AsyncOperation> &
    std::weak_ptr<Common::AsyncOperation>::operator=(Common::AsyncOperationSPtr const &) noexcept;

export namespace ServiceModel
{
    using ::ServiceModel::ReplicaStatusQueryResult;
    using ::ServiceModel::ReplicaStatusQueryResultSPtr;
    using ::ServiceModel::ReplicatorStatusQueryResult;
    using ::ServiceModel::ReplicatorStatusQueryResultSPtr;
}

export namespace Reliability
{
    using ::Reliability::ReplicaDescription;

    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::ComProxyReplicator;
        using ::Reliability::ReconfigurationAgentComponent::ComProxyReplicatorUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ComProxyStatefulService;
        using ::Reliability::ReconfigurationAgentComponent::ComProxyStatelessService;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaConfiguration;
    }
}
