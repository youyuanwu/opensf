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
        CStatefulServiceUnit(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_REPLICA_ID replicaId);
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
            /* [in] */ FABRIC_REPLICA_OPEN_MODE openMode,
            /* [in] */ IFabricStatefulServicePartition* partition,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOpen)(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricReplicator** replicator
            );
        STDMETHOD(BeginChangeRole)(
            /* [in] */ FABRIC_REPLICA_ROLE newRole,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndChangeRole)(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricStringResult** serviceEndpoint
            );
        STDMETHOD(BeginClose)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndClose)(/* [in] */ IFabricAsyncOperationContext * context);
        STDMETHOD_(void, Abort)();
        //
        // IFabricStatefulServicePartition methods.
        //
        STDMETHOD(GetPartitionInfo)(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** bufferedValue);
        STDMETHOD(GetReadStatus)(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* readStatus);
        STDMETHOD(GetWriteStatus)(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* writeStatus);
        STDMETHOD(CreateReplicator)(
            /* [in] */ IFabricStateProvider* stateProvider,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const* replicatorSettings,
            /* [out] */ IFabricReplicator ** replicator,
            /* [out] */ IFabricStateReplicator** stateReplicator
            );
        STDMETHOD(ReportLoad)(/* [in] */ ULONG metricCount, /* [in] */ const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(FABRIC_FAULT_TYPE faultType);
        //
        // IFabricStatefulServicePartition1 methods.
        //
        STDMETHOD(ReportMoveCost)(FABRIC_MOVE_COST moveCost);
        //
        // IFabricStatefulServicePartition2 methods.
        //
        STDMETHOD(ReportReplicaHealth)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation);
        STDMETHOD(ReportPartitionHealth)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation);
        //
        // IFabricStatefulServicePartition3 methods.
        //
        STDMETHOD(ReportReplicaHealth2)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation, /* [in] */ const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        STDMETHOD(ReportPartitionHealth2)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation, /* [in] */ const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        //
        // IFabricServiceGroupPartition methods.
        //
        STDMETHOD(ResolveMember)(
            /* [in] */ FABRIC_URI name,
            /* [in] */ REFIID riid,
            /* [out] */ void ** member);
        //
        // IFabricStateProvider methods.
        //
        STDMETHOD(BeginUpdateEpoch)(
            /* [in] */ FABRIC_EPOCH const* epoch,
            /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndUpdateEpoch)(
            /* [in] */ IFabricAsyncOperationContext* context
            );
        STDMETHOD(GetLastCommittedSequenceNumber)(/* [out] */ FABRIC_SEQUENCE_NUMBER* sequenceNumber);
        STDMETHOD(BeginOnDataLoss)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOnDataLoss)(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ BOOLEAN* isStateChanged
            );
        STDMETHOD(GetCopyContext)(/* [out] */ IFabricOperationDataStream** copyContextEnumerator);
        STDMETHOD(GetCopyState)(
            /* [in] */ FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
            /* [in] */ IFabricOperationDataStream* copyContextEnumerator,
            /* [out] */ IFabricOperationDataStream** copyStateEnumerator
            );
        //
        // IFabricAtomicGroupStateProvider methods.
        //
        STDMETHOD(BeginAtomicGroupCommit)(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER commitSequenceNumber,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndAtomicGroupCommit)(/* [in] */ IFabricAsyncOperationContext* context);
        STDMETHOD(BeginAtomicGroupRollback)(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER rollbackSequenceNumber,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndAtomicGroupRollback)(/* [in] */ IFabricAsyncOperationContext* context);
        STDMETHOD(BeginUndoProgress)(
            /* [in] */ FABRIC_SEQUENCE_NUMBER fromCommitSequenceNumber,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndUndoProgress)(/* [in] */ IFabricAsyncOperationContext* context);
        //
        // IFabricStateReplicator methods.
        //
        STDMETHOD(BeginReplicate)(
            /* [in] */ IFabricOperationData* operationData,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER* sequenceNumber,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicate)(/* [in] */ IFabricAsyncOperationContext* context, /* [out] */ FABRIC_SEQUENCE_NUMBER* sequenceNumber);
        STDMETHOD(GetCopyStream)(/* [out] */ IFabricOperationStream** stream);
        STDMETHOD(GetReplicationStream)(/* [out] */ IFabricOperationStream** stream);
        STDMETHOD(UpdateReplicatorSettings)(/* [in] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings);
        //
        // IFabricStateReplicator2 methods.
        //
        STDMETHOD(GetReplicatorSettings)(/* [out] */ IFabricReplicatorSettingsResult** replicatorSettings);
        //
        // IFabricInternalManagedReplicator methods
        //
        STDMETHOD(BeginReplicate2)(
            /* [in] */ ULONG bufferCount,
            /* [in] */ FABRIC_OPERATION_DATA_BUFFER_EX1 const * buffers,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER * sequenceNumber,
            /* [out] */ IFabricAsyncOperationContext ** context);
        //
        // IFabricInternalStateReplicator methods
        //
        STDMETHOD(ReserveSequenceNumber)(
            /* [in] */ BOOLEAN alwaysReserveWhenPrimary,
            /* [out] */ FABRIC_SEQUENCE_NUMBER * sequenceNumber
            );
        STDMETHOD(BeginReplicateBatch)(
            /* [in] */ IFabricBatchOperationData* operationData,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateBatch)(/* [in] */ IFabricAsyncOperationContext* context);
        STDMETHOD(GetBatchReplicationStream)(/* [out] */ IFabricBatchOperationStream** stream);
        STDMETHOD(GetReplicationQueueCounters)(/* [out] */ FABRIC_INTERNAL_REPLICATION_QUEUE_COUNTERS * counters);
        //
        // IFabricAtomicGroupStateReplicator methods.
        //
        STDMETHOD(CreateAtomicGroup)(/* [out] */ FABRIC_ATOMIC_GROUP_ID* atomicGroupId);
        STDMETHOD(BeginReplicateAtomicGroupOperation)(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ IFabricOperationData* operationData,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER* operationSequenceNumber,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupOperation)(/* [in] */ IFabricAsyncOperationContext* context, /* [out] */ FABRIC_SEQUENCE_NUMBER* operationSequenceNumber);
        STDMETHOD(BeginReplicateAtomicGroupCommit)(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER* commitSequenceNumber,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupCommit)(/* [in] */ IFabricAsyncOperationContext* context, /* [out] */ FABRIC_SEQUENCE_NUMBER* commitSequenceNumber);
        STDMETHOD(BeginReplicateAtomicGroupRollback)(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER* rollbackSequenceNumber,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicateAtomicGroupRollback)(/* [in] */ IFabricAsyncOperationContext* context, /* [out] */ FABRIC_SEQUENCE_NUMBER* rollbackSequenceNumber);
        //
        // IOperationDataFactory methods.
        //
        STDMETHOD(CreateOperationData)(
            /* [in][size_is(segmentSizesCount)] */ ULONG * segmentSizes,
            /* [in] */ ULONG segmentSizesCount,
            /* [out] */ IFabricOperationData** operationData
            );
        STDMETHOD(CreateOperationData)(
            /* [in] */ ULONG bufferCount,
            /* [in] */ FABRIC_OPERATION_DATA_BUFFER_EX1 const * buffers,
            /* [out] */ IFabricOperationData** operationData
            );
        //
        // Initialization/Cleanup the stateful service unit. Overrides from base class.
        //
        STDMETHOD(FinalConstruct)(
            /* [in] */ ServiceModel::CServiceGroupMemberDescription* serviceActivationInfo,
            /* [in] */ IFabricStatefulServiceFactory* factory
            );
        STDMETHOD(FinalDestruct)(void);
        //
        // Operation stream helper methods.
        //
        HRESULT StartOperationStreams(void);
        HRESULT EnqueueCopyOperation(/* [in][optional] */ IFabricOperation* operation);
        HRESULT EnqueueReplicationOperation(/* [in][optional] */ IFabricOperation* operation);
        HRESULT ForceDrainReplicationStream(/* [in] */ BOOLEAN waitForNullDispatch);
        HRESULT UpdateOperationStreams(/* [in] */ BOOLEAN isClosing, /* [in] */ FABRIC_REPLICA_ROLE newReplicaRole);
        HRESULT ClearOperationStreams(void);
        HRESULT DrainUpdateEpoch(void);
        //
        // TRUE if the state provider is an atomic state provider.
        //
        bool HasInnerAtomicGroupStateProvider(void) { return (NULL != innerAtomicGroupStateProvider_); }
        //
        // Inner stateful service replica query interface.
        //
        HRESULT InnerQueryInterface(/* [in] */ REFIID riid, /* [out] */ void ** ppvObject);
        //
        // Called as part of faulting or aborting the replica after report fault has been called by the service.
        //
        void InternalTerminateOperationStreams(/* [in] */ BOOLEAN forceDrainStream, /* [in] */ BOOLEAN isReportFault);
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
