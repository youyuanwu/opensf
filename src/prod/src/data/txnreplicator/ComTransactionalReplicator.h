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
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition & partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            IRuntimeFolders & runtimeFolders,
            BOOLEAN hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory & factory,
            TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            Data::Log::LogManager & logManager,
            IFabricDataLossHandler & userDataLossHandler,
            KAllocator & allocator,
            IFabricPrimaryReplicator ** primaryReplicator,
            ITransactionalReplicator::SPtr & transactionalReplicator);

        Data::LoggingReplicator::IStateProvider::SPtr GetStateProvider()
        {
            return transactionalReplicator_->GetStateProvider();
        }

        // IFabricReplicator methods
        STDMETHOD_(HRESULT, BeginOpen)(
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndOpen)(
            IFabricAsyncOperationContext * context,
            IFabricStringResult ** replicationAddress) override;

        STDMETHOD_(HRESULT, BeginChangeRole)(
            FABRIC_EPOCH const * epoch,
            FABRIC_REPLICA_ROLE role,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndChangeRole)(
            IFabricAsyncOperationContext * context) override;

        STDMETHOD_(HRESULT, BeginUpdateEpoch)(
            FABRIC_EPOCH const * epoch,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndUpdateEpoch)(
            IFabricAsyncOperationContext * context) override;

        STDMETHOD_(HRESULT, BeginClose)(
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndClose)(
            IFabricAsyncOperationContext * context)override;

        STDMETHOD_(void, Abort)()override;

        STDMETHOD_(HRESULT, GetCurrentProgress)(
            FABRIC_SEQUENCE_NUMBER * lastSequenceNumber)override;

        STDMETHOD_(HRESULT, GetCatchUpCapability)(
            FABRIC_SEQUENCE_NUMBER * fromSequenceNumber)override;
        
        // IFabricPrimaryReplicator methods
        STDMETHOD_(HRESULT, BeginOnDataLoss)(
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndOnDataLoss)(
            IFabricAsyncOperationContext * context,
            BOOLEAN * isStateChanged)override;

        STDMETHOD_(HRESULT, UpdateCatchUpReplicaSetConfiguration)(
            const FABRIC_REPLICA_SET_CONFIGURATION * currentConfiguration,
            const FABRIC_REPLICA_SET_CONFIGURATION * previousConfiguration)override;

        STDMETHOD_(HRESULT, BeginWaitForCatchUpQuorum)(
            FABRIC_REPLICA_SET_QUORUM_MODE catchUpMode,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndWaitForCatchUpQuorum)(
            IFabricAsyncOperationContext * context)override;

        STDMETHOD_(HRESULT, UpdateCurrentReplicaSetConfiguration)(
            const FABRIC_REPLICA_SET_CONFIGURATION * currentConfiguration)override;

        STDMETHOD_(HRESULT, BeginBuildReplica)(
            const FABRIC_REPLICA_INFORMATION * replica,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context)override;

        STDMETHOD_(HRESULT, EndBuildReplica)(
            IFabricAsyncOperationContext * context)override;

        STDMETHOD_(HRESULT, RemoveReplica)(
            FABRIC_REPLICA_ID replicaId)override;

        // IFabricTransactionalReplicator methods
        STDMETHOD_(HRESULT, UpdateReplicatorSettings)(
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings)override;

        // IFabricInternalReplicator methods
        STDMETHOD_(HRESULT, GetReplicatorStatus)(
            IFabricGetReplicatorStatusResult **replicatorStatus)override;

        // IFabricInternalStateReplicator methods
        STDMETHOD_(HRESULT, BeginReplicateBatch)(
            IFabricBatchOperationData * operationData,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context)override
        {
            (void)operationData;
            (void)callback;
            (void)context;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, EndReplicateBatch)(
            IFabricAsyncOperationContext * operationData)override
        {
            (void)operationData;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, ReserveSequenceNumber)(
            BOOLEAN alwaysReserveWhenPrimary,
            FABRIC_SEQUENCE_NUMBER * sequenceNumber)override
        {
            (void)alwaysReserveWhenPrimary;
            (void)sequenceNumber;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, GetBatchReplicationStream)(
            IFabricBatchOperationStream **batchStream)override
        {
            (void)batchStream;
            return E_FAIL;
        }

        STDMETHOD_(HRESULT, GetReplicationQueueCounters)(
            FABRIC_INTERNAL_REPLICATION_QUEUE_COUNTERS * counters)override;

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
                KAsyncContextBase * const parentAsyncContext,
                KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                IFabricAsyncOperationContext * context) override;

            void GetResult(IFabricStringResult ** replicatorAddress);

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorOpen(IFabricAsyncOperationContext *context, BOOLEAN expectCompletedSynchronously);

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
                KAsyncContextBase * const parentAsyncContext,
                KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                IFabricAsyncOperationContext * context) override;

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorClose(IFabricAsyncOperationContext *context, BOOLEAN expectCompletedSynchronously);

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
                FABRIC_EPOCH const * epoch,
                FABRIC_REPLICA_ROLE role,
                KAsyncContextBase * const parentAsyncContext,
                KAsyncContextBase::CompletionCallback callback);

            STDMETHOD_(void, Invoke)(
                IFabricAsyncOperationContext * context) override;

        protected:

            void OnStart();

        private:

            void OnFinishV1ReplicatorChangeRole(IFabricAsyncOperationContext *context, BOOLEAN expectCompletedSynchronously);

            ktl::Task ChangeRoleTransactionalReplicator();
            
            ComTransactionalReplicator::SPtr parent_;
            FABRIC_EPOCH epoch_;
            FABRIC_REPLICA_ROLE newRole_;
        };

        ComTransactionalReplicator(
            Data::Utilities::PartitionedReplicaId const & traceId,
            FABRIC_REPLICA_ID replicaId,
            IFabricStatefulServicePartition & partition,
            Common::ComPointer<IFabricPrimaryReplicator> & v1PrimaryReplicator,
            Data::LoggingReplicator::IStateReplicator & v1StateReplicator,
            IFabricStateProvider2Factory & factory,
            IRuntimeFolders & runtimeFolders,
            TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            Data::Log::LogManager & logManager,
            IFabricDataLossHandler & userDataLossHandler,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            BOOLEAN hasPersistedState);

        Common::ComPointer<IFabricPrimaryReplicator> primaryReplicator_;
        Common::ComPointer<IFabricStateReplicator> fabricStateReplicator_;
        Common::ComPointer<IFabricInternalReplicator> fabricInternalReplicator_;
        TransactionalReplicator::SPtr transactionalReplicator_;
        Common::atomic_bool isFaulted_;
    };
}
