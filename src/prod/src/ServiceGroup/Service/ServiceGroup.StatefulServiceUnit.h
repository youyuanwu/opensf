// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ServiceGroup.AsyncOperations.h"
#include "Reliability/Replication/IOperationDataFactory.h"

#include "ServiceGroup.OperationDataFactory.h"
#include "ServiceGroup.OperationStream.h"
#include "ServiceGroup.ServiceBaseUnit.h"

namespace ServiceModel { class CServiceGroupMemberDescription; }

namespace ServiceGroup
{
    //
    // Common typedefs.
    //
    typedef std::list<IFabricOperation*>::iterator Operations_Iterator;
    typedef std::list<CGetOperationAsyncOperationContext*>::iterator Waiters_Iterator;
        
    //
    // Stateful service group unit hosting a user stateful service replica.
    //
    class CStatefulServiceUnit : 
        public IFabricStatefulServicePartition3,
        public IFabricStateProvider,
        public IFabricAtomicGroupStateProvider,
        public IFabricStateReplicator2,
        public IFabricInternalStateReplicator,
        public IFabricAtomicGroupStateReplicator,
        public IFabricStatefulServiceReplica, 
        public Reliability::ReplicationComponent::IOperationDataFactory,
        public IFabricServiceGroupPartition,
        public IFabricInternalManagedReplicator,
        public CBaseServiceUnit
    {
    
        DENY_COPY(CStatefulServiceUnit)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulServiceUnit(FABRIC_PARTITION_ID partitionId, FABRIC_REPLICA_ID replicaId);
        virtual ~CStatefulServiceUnit(void);
    
        BEGIN_COM_INTERFACE_LIST(CStatefulServiceUnit)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatefulServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition, IFabricStatefulServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStateReplicator, IFabricStateReplicator)
            COM_INTERFACE_ITEM(IID_IFabricStateReplicator2, IFabricStateReplicator2)
            COM_INTERFACE_ITEM(IID_IFabricInternalStateReplicator, IFabricInternalStateReplicator)
            COM_INTERFACE_ITEM(IID_IFabricAtomicGroupStateReplicator, IFabricAtomicGroupStateReplicator)
            COM_INTERFACE_ITEM(Reliability::ReplicationComponent::IID_IOperationDataFactory, Reliability::ReplicationComponent::IOperationDataFactory)
            COM_INTERFACE_ITEM(IID_IFabricServiceGroupPartition, IFabricServiceGroupPartition)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition1, IFabricStatefulServicePartition1)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition2, IFabricStatefulServicePartition2)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition3, IFabricStatefulServicePartition3)
            COM_INTERFACE_ITEM(IID_IFabricInternalManagedReplicator, IFabricInternalManagedReplicator)
        END_COM_INTERFACE_LIST()
        //
        //  IFabricStatefulServiceReplica methods.
        //
        STDMETHOD(BeginOpen)(
            FABRIC_REPLICA_OPEN_MODE openMode,
            IFabricStatefulServicePartition* partition,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOpen)(
            IFabricAsyncOperationContext* context,
            IFabricReplicator** replicator
            );
        STDMETHOD(BeginChangeRole)(
            FABRIC_REPLICA_ROLE newRole,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndChangeRole)(
            IFabricAsyncOperationContext* context,
            IFabricStringResult** serviceEndpoint
            );
        STDMETHOD(BeginClose)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndClose)(IFabricAsyncOperationContext * context);
        STDMETHOD_(void, Abort)();
        //
        // IFabricStatefulServicePartition methods.
        //
        STDMETHOD(GetPartitionInfo)(const FABRIC_SERVICE_PARTITION_INFORMATION** bufferedValue);
        STDMETHOD(GetReadStatus)(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* readStatus);
        STDMETHOD(GetWriteStatus)(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* writeStatus);
        STDMETHOD(CreateReplicator)(
            IFabricStateProvider* stateProvider,
            FABRIC_REPLICATOR_SETTINGS const* replicatorSettings,
            IFabricReplicator ** replicator,
            IFabricStateReplicator** stateReplicator
            );
        STDMETHOD(ReportLoad)(ULONG metricCount, const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(FABRIC_FAULT_TYPE faultType);
        //
        // IFabricStatefulServicePartition1 methods.
        //
        STDMETHOD(ReportMoveCost)(FABRIC_MOVE_COST moveCost);
        //
        // IFabricStatefulServicePartition2 methods.
        //
        STDMETHOD(ReportReplicaHealth)(const FABRIC_HEALTH_INFORMATION* healthInformation);
        STDMETHOD(ReportPartitionHealth)(const FABRIC_HEALTH_INFORMATION* healthInformation);
        //
        // IFabricStatefulServicePartition3 methods.
        //
        STDMETHOD(ReportReplicaHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        STDMETHOD(ReportPartitionHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        //
        // IFabricServiceGroupPartition methods.
        //
        STDMETHOD(ResolveMember)(
            FABRIC_URI name,
            REFIID riid,
            void ** member);
        //
        // IFabricStateProvider methods.
        //
        STDMETHOD(BeginUpdateEpoch)(
            FABRIC_EPOCH const* epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndUpdateEpoch)(
            IFabricAsyncOperationContext* context
            );
        STDMETHOD(GetLastCommittedSequenceNumber)(FABRIC_SEQUENCE_NUMBER* sequenceNumber);
        STDMETHOD(BeginOnDataLoss)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOnDataLoss)(
            IFabricAsyncOperationContext* context,
            BOOLEAN* isStateChanged
            );
        STDMETHOD(GetCopyContext)(IFabricOperationDataStream** copyContextEnumerator);
        STDMETHOD(GetCopyState)(
            FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
            IFabricOperationDataStream* copyContextEnumerator,
            IFabricOperationDataStream** copyStateEnumerator
            );
        //
        // IFabricAtomicGroupStateProvider methods.
        //
        STDMETHOD(BeginAtomicGroupCommit)(
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            FABRIC_SEQUENCE_NUMBER commitSequenceNumber,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndAtomicGroupCommit)(IFabricAsyncOperationContext* context);
        STDMETHOD(BeginAtomicGroupRollback)(
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            FABRIC_SEQUENCE_NUMBER rollbackSequenceNumber,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndAtomicGroupRollback)(IFabricAsyncOperationContext* context);
        STDMETHOD(BeginUndoProgress)(
            FABRIC_SEQUENCE_NUMBER fromCommitSequenceNumber,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndUndoProgress)(IFabricAsyncOperationContext* context);
        //
        // IFabricStateReplicator methods.
        //
        STDMETHOD(BeginReplicate)(
            IFabricOperationData* operationData,
            IFabricAsyncOperationCallback* callback,
            FABRIC_SEQUENCE_NUMBER* sequenceNumber,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicate)(IFabricAsyncOperationContext* context, FABRIC_SEQUENCE_NUMBER* sequenceNumber);
        STDMETHOD(GetCopyStream)(IFabricOperationStream** stream);
        STDMETHOD(GetReplicationStream)(IFabricOperationStream** stream);
        STDMETHOD(UpdateReplicatorSettings)(FABRIC_REPLICATOR_SETTINGS const * replicatorSettings);
        //
        // IFabricStateReplicator2 methods.
        //
        STDMETHOD(GetReplicatorSettings)(IFabricReplicatorSettingsResult** replicatorSettings);
        //
        // IFabricInternalManagedReplicator methods
        //
        STDMETHOD(BeginReplicate2)(
            ULONG bufferCount,
            FABRIC_OPERATION_DATA_BUFFER_EX1 const * buffers,
            IFabricAsyncOperationCallback * callback,
            FABRIC_SEQUENCE_NUMBER * sequenceNumber,
            IFabricAsyncOperationContext ** context);
        //
        // IFabricInternalStateReplicator methods
        //
        STDMETHOD(ReserveSequenceNumber)(
            BOOLEAN alwaysReserveWhenPrimary,
            FABRIC_SEQUENCE_NUMBER * sequenceNumber
            );
        STDMETHOD(BeginReplicateBatch)(
            IFabricBatchOperationData* operationData,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateBatch)(IFabricAsyncOperationContext* context);
        STDMETHOD(GetBatchReplicationStream)(IFabricBatchOperationStream** stream);
        STDMETHOD(GetReplicationQueueCounters)(FABRIC_INTERNAL_REPLICATION_QUEUE_COUNTERS * counters);
        //
        // IFabricAtomicGroupStateReplicator methods.
        //
        STDMETHOD(CreateAtomicGroup)(FABRIC_ATOMIC_GROUP_ID* atomicGroupId);
        STDMETHOD(BeginReplicateAtomicGroupOperation)(
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            IFabricOperationData* operationData,
            IFabricAsyncOperationCallback* callback,
            FABRIC_SEQUENCE_NUMBER* operationSequenceNumber,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupOperation)(IFabricAsyncOperationContext* context, FABRIC_SEQUENCE_NUMBER* operationSequenceNumber);
        STDMETHOD(BeginReplicateAtomicGroupCommit)(
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            IFabricAsyncOperationCallback* callback,
            FABRIC_SEQUENCE_NUMBER* commitSequenceNumber,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupCommit)(IFabricAsyncOperationContext* context, FABRIC_SEQUENCE_NUMBER* commitSequenceNumber);
        STDMETHOD(BeginReplicateAtomicGroupRollback)(
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            IFabricAsyncOperationCallback* callback,
            FABRIC_SEQUENCE_NUMBER* rollbackSequenceNumber,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupRollback)(IFabricAsyncOperationContext* context, FABRIC_SEQUENCE_NUMBER* rollbackSequenceNumber);
        //
        // IOperationDataFactory methods.
        //
        STDMETHOD(CreateOperationData)(
            ULONG * segmentSizes,
            ULONG segmentSizesCount,
            IFabricOperationData** operationData
            );
        STDMETHOD(CreateOperationData)(
            ULONG bufferCount,
            FABRIC_OPERATION_DATA_BUFFER_EX1 const * buffers,
            IFabricOperationData** operationData
            );
        //
        // Initialization/Cleanup the stateful service unit. Overrides from base class.
        //
        STDMETHOD(FinalConstruct)(
            ServiceModel::CServiceGroupMemberDescription* serviceActivationInfo,
            IFabricStatefulServiceFactory* factory
            );
        STDMETHOD(FinalDestruct)(void);
        //
        // Operation stream helper methods.
        //
        HRESULT StartOperationStreams(void);
        HRESULT EnqueueCopyOperation(IFabricOperation* operation);
        HRESULT EnqueueReplicationOperation(IFabricOperation* operation);
        HRESULT ForceDrainReplicationStream(BOOLEAN waitForNullDispatch);
        HRESULT UpdateOperationStreams(BOOLEAN isClosing, FABRIC_REPLICA_ROLE newReplicaRole);
        HRESULT ClearOperationStreams(void);
        HRESULT DrainUpdateEpoch(void);
        //
        // TRUE if the state provider is an atomic state provider.
        //
        bool HasInnerAtomicGroupStateProvider(void) { return (NULL != innerAtomicGroupStateProvider_); }
        //
        // Inner stateful service replica query interface.
        //
        HRESULT InnerQueryInterface(REFIID riid, void ** ppvObject);
        //
        // Called as part of faulting or aborting the replica after report fault has been called by the service.
        //
        void InternalTerminateOperationStreams(BOOLEAN forceDrainStream, BOOLEAN isReportFault);
        //
        // Used to release resources acquired during open.
        //
        void FixUpFailedOpen(void);
    
    private:
        //
        // Signals when the outer object have been destructed.
        //
        BOOLEAN outerStateReplicatorDestructed_;
        //
        // Outer stateful service partition. System provided.
        //
        IFabricStatefulServicePartition3* outerStatefulServicePartition_;
        //
        // Outer service group partition.
        //
        IFabricServiceGroupPartition* outerServiceGroupPartition_;
        //
        // Replica id of this stateful service unit. System provided.
        //
        FABRIC_REPLICA_ID replicaId_;
        //
        // Service replica contained by the service group unit. User service provided.
        //
        IFabricStatefulServiceReplica* innerStatefulServiceReplica_;
        //
        // State provider from the service replica. User service provided.
        //
        IFabricStateProvider* innerStateProvider_;
        //
        // State provider from the service replica. User service provided.
        //
        IFabricAtomicGroupStateProvider* innerAtomicGroupStateProvider_;
        //
        // Outer state replicator. System provided.
        //
        IFabricStateReplicator2* outerStateReplicator_;
        //
        // Atomic set outer state replicator. System provided.
        //
        IFabricAtomicGroupStateReplicator* outerAtomicGroupStateReplicator_;
        //
        // Cached service endpoint. Service replica provided.
        //
        IFabricStringResult* serviceEndpoint_;
        //
        // Current replica role of this stateful service unit.
        //
        FABRIC_REPLICA_ROLE currentReplicaRole_;
        //
        // New proposed replica role of this stateful service unit. Has same value as currentReplicaRole_ except during a change role operation.
        //
        FABRIC_REPLICA_ROLE proposedReplicaRole_;
        //
        // Copy operation stream.
        //
        COperationStream* copyOperationStream_;
        BOOLEAN copyStreamDrainingStarted_;
        //
        // Replication operation stream.
        //
        COperationStream* replicationOperationStream_;
        BOOLEAN replicationStreamDrainingStarted_;
        //
        // Signals that this replica is closing.
        //
        BOOLEAN isClosing_;
    };
}
