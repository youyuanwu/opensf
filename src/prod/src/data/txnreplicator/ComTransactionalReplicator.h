// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    //
    // Entry point to the replicator from failover subsystem
    // This class inherits from the IFabricPrimaryReplicator, which the RAP uses to talk to the replicator 
    //
    // There are 2 categories of methods in this class
    //      1. Pass through to V1 replicator - API's specific to the IFabricPrimaryReplicator like catchup, UC etc are just a pass through to the V1 replicator
    //      2. Lifecycle API's - Open, Close, Abort and ChangeRole API's are first forwarded to the V1 replicator and then invoked on the Transactional Replicator
    //
    class ComTransactionalReplicator final
        : public KObject<ComTransactionalReplicator>
        , public KShared<ComTransactionalReplicator>
        , public IFabricPrimaryReplicator
        , public IFabricTransactionalReplicator
        , public IFabricInternalReplicator
        , public IFabricReplicatorCatchupSpecificQuorum
        , public IFabricInternalStateReplicator
        , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TR>
    {
        K_FORCE_SHARED(ComTransactionalReplicator)

        K_BEGIN_COM_INTERFACE_LIST(ComTransactionalReplicator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricReplicator)
            COM_INTERFACE_ITEM(IID_IFabricReplicator, IFabricReplicator)
            COM_INTERFACE_ITEM(IID_IFabricPrimaryReplicator, IFabricPrimaryReplicator)
            COM_INTERFACE_ITEM(IID_IFabricTransactionalReplicator, IFabricTransactionalReplicator)
            COM_INTERFACE_ITEM(IID_IFabricInternalReplicator, IFabricInternalReplicator)
            COM_INTERFACE_ITEM(IID_IFabricReplicatorCatchupSpecificQuorum, IFabricReplicatorCatchupSpecificQuorum)
            COM_INTERFACE_ITEM(IID_IFabricInternalStateReplicator, IFabricInternalStateReplicator)
        K_END_COM_INTERFACE_LIST()

    public:

        //
        // To be used by services to create the replicator
        //
        static NTSTATUS Create(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition & partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in] */ IRuntimeFolders & runtimeFolders,
            /* [in] */ BOOLEAN hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory & factory,
            /* [in] */ TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            /* [in] */ TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            /* [in] */ Data::Log::LogManager & logManager,
            /* [in] */ IFabricDataLossHandler & userDataLossHandler,
            /* [in] */ KAllocator & allocator,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ ITransactionalReplicator::SPtr & transactionalReplicator);

        Data::LoggingReplicator::IStateProvider::SPtr GetStateProvider()
        {
            return transactionalReplicator_->GetStateProvider();
        }

        // IFabricReplicator methods
        STDMETHOD_(HRESULT, BeginOpen)(
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndOpen)(
            /* [in] */ IFabricAsyncOperationContext * context,
            /* [out] */ IFabricStringResult ** replicationAddress) override;

        STDMETHOD_(HRESULT, BeginChangeRole)(
            /* [in] */ FABRIC_EPOCH const * epoch,
            /* [in] */ FABRIC_REPLICA_ROLE role,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndChangeRole)(
            /* [in] */ IFabricAsyncOperationContext * context) override;

        STDMETHOD_(HRESULT, BeginUpdateEpoch)(
            /* [in] */ FABRIC_EPOCH const * epoch,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndUpdateEpoch)(
            /* [in] */ IFabricAsyncOperationContext * context) override;

        STDMETHOD_(HRESULT, BeginClose)(
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndClose)(
            /* [in] */ IFabricAsyncOperationContext * context)override;

        STDMETHOD_(void, Abort)()override;

        STDMETHOD_(HRESULT, GetCurrentProgress)(
            /* [out] */ FABRIC_SEQUENCE_NUMBER * lastSequenceNumber)override;

        STDMETHOD_(HRESULT, GetCatchUpCapability)(
            /* [out] */ FABRIC_SEQUENCE_NUMBER * fromSequenceNumber)override;
        
        // IFabricPrimaryReplicator methods
        STDMETHOD_(HRESULT, BeginOnDataLoss)(
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndOnDataLoss)(
            /* [in] */ IFabricAsyncOperationContext * context,
            /* [out] */ BOOLEAN * isStateChanged)override;

        STDMETHOD_(HRESULT, UpdateCatchUpReplicaSetConfiguration)(
            /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION * currentConfiguration,
            /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION * previousConfiguration)override;

        STDMETHOD_(HRESULT, BeginWaitForCatchUpQuorum)(
            /* [in] */ FABRIC_REPLICA_SET_QUORUM_MODE catchUpMode,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndWaitForCatchUpQuorum)(
            /* [in] */ IFabricAsyncOperationContext * context)override;

        STDMETHOD_(HRESULT, UpdateCurrentReplicaSetConfiguration)(
            /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION * currentConfiguration)override;

        STDMETHOD_(HRESULT, BeginBuildReplica)(
            /* [in] */ const FABRIC_REPLICA_INFORMATION * replica,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndBuildReplica)(
            /* [in] */ IFabricAsyncOperationContext * context)override;

        STDMETHOD_(HRESULT, RemoveReplica)(
            /* [in] */ FABRIC_REPLICA_ID replicaId)override;

        // IFabricTransactionalReplicator methods
        STDMETHOD_(HRESULT, UpdateReplicatorSettings)(
            /* [in] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings)override;

        // IFabricInternalReplicator methods
        STDMETHOD_(HRESULT, GetReplicatorStatus)(
            /* [in] */ IFabricGetReplicatorStatusResult **replicatorStatus)override;

        // IFabricInternalStateReplicator methods
        STDMETHOD_(HRESULT, BeginReplicateBatch)(
            /* [in] */ IFabricBatchOperationData * operationData,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ IFabricAsyncOperationContext ** context)override
        {
            (void)operationData;
            (void)callback;
            (void)context;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, EndReplicateBatch)(
            /* [in] */ IFabricAsyncOperationContext * operationData)override
        {
            (void)operationData;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, ReserveSequenceNumber)(
            /* [in] */ BOOLEAN alwaysReserveWhenPrimary,
            /* [out] */ FABRIC_SEQUENCE_NUMBER * sequenceNumber)override
        {
            (void)alwaysReserveWhenPrimary;
            (void)sequenceNumber;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, GetBatchReplicationStream)(
            /* [in] */ IFabricBatchOperationStream **batchStream)override
        {
            (void)batchStream;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, GetReplicationQueueCounters)(
            /* [out] */ FABRIC_INTERNAL_REPLICATION_QUEUE_COUNTERS * counters)override;

        void Test_SetFaulted();

    private:

        //
        // KTL based Async operation to open the v1 replicator and then open the transactional replicator
        //
        class ComAsyncOpenContext
            : public Ktl::Com::FabricAsyncContextBase
            , public IFabricAsyncOperationCallback
        {
            friend ComTransactionalReplicator;

            K_FORCE_SHARED(ComAsyncOpenContext)

            K_BEGIN_COM_INTERFACE_LIST(ComAsyncOpenContext)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationCallback)
                COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
            K_END_COM_INTERFACE_LIST()

        public:

            HRESULT StartOpen(
                /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                /* [in] */ IFabricAsyncOperationContext * context) override;

            void GetResult(/* [out] */ IFabricStringResult ** replicatorAddress);

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorOpen(/* [in] */ IFabricAsyncOperationContext *context, /* [in] */ BOOLEAN expectCompletedSynchronously);

            ktl::Task OpenTransactionalReplicator();
            
            ComTransactionalReplicator::SPtr parent_;
            Common::ComPointer<IFabricStringResult> replicatorAddress_;
        };
    
        //
        // KTL based Async operation to close the v1 replicator and then close the transactional replicator
        //
        class ComAsyncCloseContext
            : public Ktl::Com::FabricAsyncContextBase
            , public IFabricAsyncOperationCallback
        {
            friend ComTransactionalReplicator;

            K_FORCE_SHARED(ComAsyncCloseContext)

            K_BEGIN_COM_INTERFACE_LIST(ComAsyncCloseContext)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationCallback)
                COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
            K_END_COM_INTERFACE_LIST()

        public:

            HRESULT StartClose(
                /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                /* [in] */ IFabricAsyncOperationContext * context) override;

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorClose(/* [in] */ IFabricAsyncOperationContext *context, /* [in] */ BOOLEAN expectCompletedSynchronously);

            ktl::Task CloseTransactionalReplicator();
            
            ComTransactionalReplicator::SPtr parent_;
        };

        //
        // KTL based Async operation to Change role the v1 replicator and then the transactional replicator
        //
        class ComAsyncChangeRoleContext
            : public Ktl::Com::FabricAsyncContextBase
            , public IFabricAsyncOperationCallback
        {
            friend ComTransactionalReplicator;

            K_FORCE_SHARED(ComAsyncChangeRoleContext)

            K_BEGIN_COM_INTERFACE_LIST(ComAsyncChangeRoleContext)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationCallback)
                COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
            K_END_COM_INTERFACE_LIST()

        public:

            HRESULT StartChangeRole(
                /* [in] */ FABRIC_EPOCH const * epoch,
                /* [in] */ FABRIC_REPLICA_ROLE role,
                /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                /* [in] */ IFabricAsyncOperationContext * context) override;

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorChangeRole(/* [in] */ IFabricAsyncOperationContext *context, /* [in] */ BOOLEAN expectCompletedSynchronously);

            ktl::Task ChangeRoleTransactionalReplicator();
            
            ComTransactionalReplicator::SPtr parent_;
            FABRIC_EPOCH epoch_;
            FABRIC_REPLICA_ROLE newRole_;
        };

        ComTransactionalReplicator(
            /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ IFabricStatefulServicePartition & partition,
            /* [in] */ Common::ComPointer<IFabricPrimaryReplicator> & v1PrimaryReplicator,
            /* [in] */ Data::LoggingReplicator::IStateReplicator & v1StateReplicator,
            /* [in] */ IFabricStateProvider2Factory & factory,
            /* [in] */ IRuntimeFolders & runtimeFolders,
            /* [in] */ TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            /* [in] */ TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            /* [in] */ Data::Log::LogManager & logManager,
            /* [in] */ IFabricDataLossHandler & userDataLossHandler,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ BOOLEAN hasPersistedState);

        Common::ComPointer<IFabricPrimaryReplicator> primaryReplicator_;
        Common::ComPointer<IFabricStateReplicator> fabricStateReplicator_;
        Common::ComPointer<IFabricInternalReplicator> fabricInternalReplicator_;
        TransactionalReplicator::SPtr transactionalReplicator_;
        Common::atomic_bool isFaulted_;
    };
}
