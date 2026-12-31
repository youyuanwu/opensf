// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include "ServiceGroup.AsyncOperations.h"
#include "ServiceGroup.PerformanceCounters.h"
#include "ServiceGroup.OperationDataStream.h"
#include "ServiceGroup.ReplicatorSettings.h"
#include "ServiceGroup.AtomicGroup.h"
#include "ServiceGroup.ServiceBase.h"
#include "ServiceGroup.StatefulServiceUnit.h"

namespace ServiceModel { class CServiceGroupDescription; }

namespace ServiceGroup
{
    //
    // The set of states in which an atomic group can exist.
    //
    namespace AtomicGroupStatus
    {
        enum Enum
        {
            IN_FLIGHT = 0,
            ROLLING_BACK = 1,
            COMMITTING = 2,
        };

        void WriteToTextWriter(/* [in] */ Common::TextWriter & w, Enum val);
    }

    #define ATOMIC_GROUP_STATUS_TEXT(x) \
        (AtomicGroupStatus::IN_FLIGHT == x)    ? TraceAtomicGroupStatusInFlight    : ( \
        (AtomicGroupStatus::ROLLING_BACK == x) ? TraceAtomicGroupStatusRollingBack : ( \
        (AtomicGroupStatus::COMMITTING == x)   ? TraceAtomicGroupStatusCommitting  : ( \
                              TraceAtomicGroupStatusInvalid       ))) \

    enum UpdateOperationStreamsReason
    {
        CHANGE_ROLE,
        CLOSE,
        ABORT
    };
    
    //
    // This represents the state of each atomic group participant.
    //
    class ParticipantState : public Serialization::FabricSerializable
    {
    public:
        ParticipantState()
        {
            replicating = replicated = 0;
            createdSequenceNumber = INT64_MAX;
        }

    public:
        //
        // Replicated operations that are still in flight for this participant.
        //
        std::int32_t replicating;
        //
        // Replicated operations that have been acked for this participant.
        //
        std::int32_t replicated;
        //
        // Replication LSN that created this participant.
        //
        LONGLONG createdSequenceNumber;
        //
        // Serialized fields.
        //
        FABRIC_FIELDS_01(createdSequenceNumber);
    };

    //
    // Atomic group state maintained by the service group. It is copied when replicas are being built.
    //
    class AtomicGroupState : public Serialization::FabricSerializable
    {
    public:
        AtomicGroupState()
        {
            status = AtomicGroupStatus::IN_FLIGHT;
            replicating = replicated = 0;
            terminator.assign(Common::Guid::Empty());
            createdSequenceNumber = INT64_MAX;
            terminationFailed = false;
        }

    public:
        //
        // Current status of the atomic group.
        //
        AtomicGroupStatus::Enum status;
        //
        // Current participants in the atomic group.
        //
        std::map<Common::Guid, ParticipantState> participants;
        //
        // Replicated operations that are still in flight across all participants.
        //
        std::int32_t replicating;
        //
        // Replicated operations that have beena acked across all participants.
        //
        std::int32_t replicated;
        //
        // Participant that terminates the atomic group by calling commit or rollback.
        //
        Common::Guid terminator;
        //
        // Replication LSN that created this atomic group.
        //
        LONGLONG createdSequenceNumber;
        //
        // Set to TRUE if commit/rollback operation has failed.
        //
        bool terminationFailed;
        //
        // Serialized fields.
        //
        FABRIC_FIELDS_04(
            status,
            participants,
            terminator,
            createdSequenceNumber);
    };

    //
    // Common typedefs.
    //
    typedef std::map<FABRIC_ATOMIC_GROUP_ID, AtomicGroupState>::iterator AtomicGroup_AtomicState_Iterator;
    typedef std::pair<FABRIC_ATOMIC_GROUP_ID, AtomicGroupState> AtomicGroup_AtomicState_Pair;
    typedef std::pair<std::map<FABRIC_ATOMIC_GROUP_ID, AtomicGroupState>::iterator, bool> AtomicGroup_AtomicState_Insert;
    typedef std::map<Common::Guid, std::set<FABRIC_ATOMIC_GROUP_ID>>::iterator Participant_AtomicGroup_Iterator;
    typedef std::pair<Common::Guid, std::set<FABRIC_ATOMIC_GROUP_ID>> Participant_AtomicGroup_Pair;
    typedef std::pair<std::set<FABRIC_ATOMIC_GROUP_ID>::iterator, bool> Participant_AtomicGroup_Insert;
    typedef std::map<Common::Guid, ParticipantState>::iterator Participant_ParticipantState_Iterator;
    typedef std::pair<std::map<Common::Guid, ParticipantState>::iterator, bool> Participant_ParticipantState_Insert;
    typedef std::pair<Common::Guid, ParticipantState> Participant_ParticipantState_Pair;
    typedef std::map<Common::Guid, ParticipantState>::const_iterator Participant_ParticipantState_Iterator_Const;
    typedef std::map<Common::Guid, ParticipantState>::const_iterator Participant_ParticipantState_Iterator_Const;

    class COperationStreamCallback;

    //
    // Class implementing a service group stateful partition hosting a collection of stateful services.
    //
    class CStatefulServiceGroup : 
        public IFabricStatefulServicePartition3,
        public IFabricStatefulServiceReplica, 
        public IFabricStateProvider, 
        public IFabricStateReplicator2,
        public IFabricAtomicGroupStateReplicator,
        public IFabricServiceGroupPartition,
        public IFabricConfigurationPackageChangeHandler,
        public CBaseServiceGroup
    {
        DENY_COPY(CStatefulServiceGroup)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulServiceGroup(FABRIC_REPLICA_ID replicaId);
        virtual ~CStatefulServiceGroup(void);
    
        BEGIN_COM_INTERFACE_LIST(CStatefulServiceGroup)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatefulServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition, IFabricStatefulServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServiceReplica, IFabricStatefulServiceReplica)
            COM_INTERFACE_ITEM(IID_IFabricStateProvider, IFabricStateProvider)
            COM_INTERFACE_ITEM(IID_IFabricStateReplicator, IFabricStateReplicator)
            COM_INTERFACE_ITEM(IID_IFabricStateReplicator2, IFabricStateReplicator2)
            COM_INTERFACE_ITEM(IID_IFabricAtomicGroupStateReplicator, IFabricAtomicGroupStateReplicator)
            COM_INTERFACE_ITEM(IID_IFabricServiceGroupPartition, IFabricServiceGroupPartition)
            COM_INTERFACE_ITEM(IID_IServiceGroupReport, IServiceGroupReport)
            COM_INTERFACE_ITEM(IID_IFabricConfigurationPackageChangeHandler, IFabricConfigurationPackageChangeHandler)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition1, IFabricStatefulServicePartition1)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition2, IFabricStatefulServicePartition2)
            COM_INTERFACE_ITEM(IID_IFabricStatefulServicePartition3, IFabricStatefulServicePartition3)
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
        // IFabricStateReplicator methods.
        //
        STDMETHOD(BeginReplicate)(
            /* [in] */ IFabricOperationData* operationData,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ FABRIC_SEQUENCE_NUMBER* sequenceNumber,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndReplicate)(/* [in] */ IFabricAsyncOperationContext* context,  /* [out] */ FABRIC_SEQUENCE_NUMBER* sequenceNumber);
        STDMETHOD(GetCopyStream)(/* [out] */ IFabricOperationStream** stream);
        STDMETHOD(GetReplicationStream)(/* [out] */ IFabricOperationStream** stream);
        STDMETHOD(UpdateReplicatorSettings)(/* [in] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings);
        STDMETHOD(GetReplicatorSettings)(/* [out] */ IFabricReplicatorSettingsResult** replicatorSettingsResult);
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
        STDMETHOD(ReportFault)(/* [in] */ FABRIC_FAULT_TYPE faultType);
        //
        // IFabricStatefulServicePartition1 methods.
        //
        STDMETHOD(ReportMoveCost)(/* [in] */ FABRIC_MOVE_COST moveCost);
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
        // IServiceGroupReport methods.
        //
        STDMETHOD(ReportLoad)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ ULONG metricCount, /* [in] */ const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_FAULT_TYPE faultType);
        STDMETHOD(ReportMoveCost)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_MOVE_COST moveCost);
        //
        // IFabricConfigurationPackageChangeHandler
        //
        void STDMETHODCALLTYPE OnPackageAdded( 
            /* [in] */ IFabricCodePackageActivationContext *source,
            /* [in] */ IFabricConfigurationPackage *configPackage);
        void STDMETHODCALLTYPE OnPackageRemoved( 
            /* [in] */ IFabricCodePackageActivationContext *source,
            /* [in] */ IFabricConfigurationPackage *configPackage);
        void STDMETHODCALLTYPE OnPackageModified( 
            /* [in] */ IFabricCodePackageActivationContext *source,
            /* [in] */ IFabricConfigurationPackage *previousConfigPackage,
            /* [in] */ IFabricConfigurationPackage *configPackage);
        //
        // Initialize/Cleanup of the service group. Overriden from base class.
        //
        STDMETHOD(FinalConstruct)(
            /* [in] */ ServiceModel::CServiceGroupDescription* serviceGroupActivationInfo,
            /* [in] */ const std::map<std::wstring, IFabricStatefulServiceFactory*>& statefulServiceFactories,
            /* [in] */ const std::map<std::wstring, IFabricStatelessServiceFactory*>& statelessServiceFactories,
            /* [in] */ IFabricCodePackageActivationContext* activationContext,
            /* [in] */ LPCWSTR serviceTypeName
            );
        STDMETHOD(FinalDestruct)(void);
    
    protected:
        //
        // Helper methods.
        //
        HRESULT DoOpen(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        void FixUpFailedOpen(void);
        HRESULT DoClose(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        HRESULT DoChangeRole(
            /* [in] */ FABRIC_REPLICA_ROLE newReplicaRole,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        HRESULT DoUpdateEpoch(
            /* [in] */ FABRIC_EPOCH const & epoch,
            /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        HRESULT DoOnDataLoss(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        HRESULT DoGetCopyContext(/* [out] */ IFabricOperationDataStream** copyContextEnumerator);
        HRESULT DoGetCopyState(
            /* [in] */ FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
            /* [in] */ IFabricOperationDataStream* copyContextEnumerator,
            /* [out] */ IFabricOperationDataStream** copyStateEnumerator
            );
        HRESULT DoAtomicGroupCommitRollback(
            /* [in] */ BOOLEAN isCommit,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        HRESULT CreateAtomicGroupCommitRollbackOperation(
            /* [in] */ BOOLEAN isCommit,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [out] */ CCompositeAsyncOperationAsync** operation);
        //
        // Retrieve enumerators for copy context.
        //
        HRESULT GetCopyContextEnumerators(/* [out] */ std::map<Common::Guid, IFabricOperationDataStream*>& copyContextEnumerators);
        //
        // Retrieve enumerators for copy state.
        //
        HRESULT GetCopyStateEnumerators(
            /* [in] */ FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
            /* [in] */ std::map<Common::Guid, COperationDataStream*>& serviceCopyContextEnumerators,
            /* [out] */ std::map<Common::Guid, IFabricOperationDataStream*>& serviceCopyStateEnumerators
            );
        //
        // Operation stream related routines.
        //
        HRESULT StartInnerOperationStreams(void);
        HRESULT StartOperationStreams(void);
        HRESULT DrainOperationStream(/* [in] */ BOOLEAN isCopy);
        HRESULT CompleteStreamOperation(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [in] */ BOOLEAN isCopy
            );
        HRESULT CompleteCopyOperation(
            /* [in] */ IFabricAsyncOperationContext* context
            );
        HRESULT CompleteSingleCopyOperation(
            /* [in] */ const Common::Guid& serviceGroupUnitPartition,
            /* [in] */ FABRIC_OPERATION_TYPE operationType,
            /* [in] */ CStatefulServiceUnit* statefulServiceUnit,
            /* [in] */ IFabricOperation* operation
            );
        HRESULT CompleteReplicationOperation(
            /* [in] */ IFabricAsyncOperationContext* context
            );
        HRESULT CompleteSingleReplicationOperation(
            /* [in] */ const Common::Guid& serviceGroupUnitPartition,
            /* [in] */ FABRIC_OPERATION_TYPE operationType,
            /* [in] */ CStatefulServiceUnit* statefulServiceUnit,
            /* [in] */ IFabricOperation* operation
            );
        HRESULT CompleteAtomicGroupReplicationOperation(
            /* [in] */ const Common::Guid& serviceGroupUnitParticipantPartition,
            /* [in] */ FABRIC_OPERATION_TYPE operationType,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ std::int64_t sequenceNumber,
            /* [in] */ CStatefulServiceUnit* statefulServiceUnit,
            /* [in] */ IFabricOperation* operation
            );
        HRESULT UpdateOperationStreams(/* [in] */ UpdateOperationStreamsReason reason, /* [in] */ FABRIC_REPLICA_ROLE newReplicaRole);
        //
        // Replicator settings related methods
        //
        HRESULT GetReplicatorSettingsFromActivationContext(/* [in] */ ReplicatorSettings & replicatorSettings);
        HRESULT RegisterConfigurationChangeHandler();
        HRESULT UnregisterConfigurationChangeHandler();
        //
        // The callback used for the operation stream requires access to routines in this class.
        //
        friend class COperationStreamCallback;
        //
        // The operation for rollback requires access to routines in this class
        //
        friend class CStatefulCompositeRollbackUpdateEpochOperationAsync;
        friend class CStatefulCompositeRollbackCloseOperationAsync;
        friend class CStatefulCompositeRollbackChangeRoleOperationAsync;
        //
        // The operation for completing committed or rolled back atomic groups requires access to routines in this class
        //
        friend class CCompositeAtomicGroupCommitRollbackOperationAsync;
        //
        // Helper functions.
        //
        bool IsServiceGroupRelatedOperation(FABRIC_PARTITION_ID const & partitionId)
        {
            return (partitionId == partitionId_.AsGUID()) || (partitionId == Common::Guid::Empty().AsGUID());
        }

    protected:
        enum OperationStatus
        {
            REPLICATING,
            REPLICATED,
            COPYING
        };
        //
        // Atomic group related helper routines.
        //
        HRESULT CreateRollbackAtomicGroupsOperation(
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [out] */ CCompositeAsyncOperationAsync** operation);
        HRESULT RefreshAtomicGroup(
            /* [in] */ FABRIC_OPERATION_TYPE operationType,
            /* [in] */ OperationStatus operationStatus,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ const Common::Guid& participant,
            /* [in] */ const std::wstring & participantName
            );
        HRESULT ErrorFixupAtomicGroup(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ const Common::Guid& participant,
            /* [in] */ const std::wstring & participantName
            );
        HRESULT RemoveAtomicGroup(/* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId, /* [in] */ OperationStatus operationStatus);
        HRESULT RemoveAtomicGroupOnCommitRollback(/* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId);
        void UpdateLastCommittedLSN(/* [in] */ std::int64_t lsn);
        void SetAtomicGroupSequenceNumber(
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ const Common::Guid& participant,
            /* [in] */ std::int64_t sequenceNumber
            );
        void SetAtomicGroupsReplicationDone(void);
        void DrainAtomicGroupsReplication(void);
        void RemoveAtomicGroupsOnUpdateEpoch(FABRIC_EPOCH const & epoch, FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber);
        void RemoveAllAtomicGroups();
        //
        // Gets the member with the specified id.
        //
        HRESULT GetStatefulServiceUnit(/* [in] */ const Common::Guid & id, /* [out] */ CStatefulServiceUnit** unit);
        //
        // Called as part of faulting the replica after report fault has been called by the service.
        //
        void InternalAbort(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ BOOLEAN isReportFault);

    private:
        //
        // Signals when the outer object have been destructed.
        //
        bool outerStateReplicatorDestructed_;
        //
        // Replica id of this stateful service group. System provided.
        //
        FABRIC_REPLICA_ID replicaId_;
        //
        // Simulated partition to stateful service unit map.
        //
        std::map<Common::Guid, CStatefulServiceUnit*> innerStatefulServiceUnits_;
        std::map<Common::Guid, bool> innerStatefulServiceUnitsCopyCompletion_;
        std::map<Common::Guid, bool>::iterator copyCompletionIterator_;
        //
        // Common typedefs.
        //
        typedef std::pair<Common::Guid, CStatefulServiceUnit*> PartitionId_StatefulServiceUnit_Pair;
        typedef std::map<Common::Guid, CStatefulServiceUnit*>::iterator PartitionId_StatefulServiceUnit_Iterator;
        typedef std::pair<PartitionId_StatefulServiceUnit_Iterator, bool> PartitionId_StatefulServiceUnit_Insert;
        typedef std::pair<Common::Guid, bool> PartitionId_CopyCompletion_Pair;
        //
        // The stateful service partition. System provided.
        //
        IFabricStatefulServicePartition3* outerStatefulServicePartition_;
        //
        // Outer shared state replicator. System provided.
        //
        IFabricStateReplicator2* outerStateReplicator_;
        //
        // Outer shared replicator. System provided.
        //
        IFabricReplicator* outerReplicator_;
        //
        // Current replica role of this stateful service unit.
        //
        FABRIC_REPLICA_ROLE currentReplicaRole_;
        //
        // Specifies if the service group is persisted. This is populated as part of the service group initialization.
        //
        bool hasPersistedState_;
        //
        // Operation stream callbacks.
        //
        COperationStreamCallback* replicationOperationStreamCallback_;
        COperationStreamCallback* copyOperationStreamCallback_;
        //
        // Operation stream events. They signal operation stream termination.
        //
        Common::ManualResetEvent lastReplicationOperationDispatched_;
        Common::ManualResetEvent lastCopyOperationDispatched_;
        size_t lastCopyOperationCount_;
        //
        // Replication and copy operation streams. System provided.
        //
        IFabricOperationStream* outerReplicationOperationStream_;
        IFabricOperationStream* outerCopyOperationStream_;
        //
        // Flags maintaining state around system operation streams.
        //
        bool replicationStreamDrainingStarted_;
        bool copyStreamDrainingStarted_;
        bool streamsEnding_;
        //
        // Mode with which the replica was opened
        //
        FABRIC_REPLICA_OPEN_MODE openMode_;

    private:
        //
        // Atomic set id sequence.
        //
        std::atomic<std::int64_t> sequenceAtomicGroupId_;
        //
        // Atomic set volatile state.
        //
        std::map<FABRIC_ATOMIC_GROUP_ID, AtomicGroupState> atomicGroups_;
        //
        // LSN that was last committed during an atomic group. It is used to avoid phantoms
        // during copy operations that race with replication operations.
        //
        std::int64_t lastCommittedLSN_;
        //
        // The current epoch of this replica. Copied duing replica build.
        //
        FABRIC_EPOCH currentEpoch_;
        //
        // Sequnce number received in update epoch calls.
        //
        std::int64_t previousEpochLsn_;
        //
        // TRUE after the atomic group copy state has been seen by a replica being built.
        //
        bool isAtomicGroupCopied_;
        //
        // Atomic set state concurrency control.
        //
        Common::RwLock lockAtomicGroups_;
        //
        // Event signaled when the atomic group state has been copied.
        //
        Common::ManualResetEvent atomicGroupCopyDoneSignal_;
        //
        // Used to synchronize update epoch with still ongoing end replicate operations.
        //
        std::unique_ptr<Common::ManualResetEvent> atomicGroupReplicationDoneSignal_;
        //
        // Coordinates access to atomicGroupReplicationDoneSignal_
        //
        Common::RwLock lockAtomicGroupReplication_;

        AtomicGroupStateReplicatorCountersSPtr atomicGroupStateReplicatorCounters_;

    private:
        //
        // Activation context of the replica. 
        // If set the set service group registers for configuration changes and updates the replicator settings 
        //
        IFabricCodePackageActivationContext * activationContext_;
        //
        // ServiceTypeName used to locate the replicator settings in the service manifest
        //
        std::wstring serviceTypeName_;
        //
        // IFabricConfigurationPackageChangeHandler callback handle
        //
        LONGLONG configurationChangedCallbackHandle_;
        //
        // Name of the config package containing replicator settings
        //
        std::wstring replicatorSettingsConfigPackageName_;
        //
        // Indicates whether replicator settings are specified in a config package
        //
        bool useReplicatorSettingsFromConfigPackage_;
        //
        // Used to coordinate the execution of the operation pump with report fault.
        //
        Common::RwLock lockFaultReplica_;
        //
        // TRUE if report fault has been observed.
        //
        bool isReplicaFaulted_;
    };

    //
    // Operation stream callback. Same class is used for both copy and replication streams.
    //
    class COperationStreamCallback : 
        public IFabricAsyncOperationCallback, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(COperationStreamCallback)

    public:
        //
        // Constructor/Destructor.
        //
        COperationStreamCallback(/* [in] */ CStatefulServiceGroup* const statefulServiceGroup, /* [in] */ BOOLEAN isCopyStream) : statefulServiceGroup_(statefulServiceGroup)
        {
            WriteNoise(TraceSubComponentStatefulServiceGroupOperationStreams, "this={0} - ctor", this);

            ASSERT_IF(NULL == statefulServiceGroup, "Unexpected");
            
            statefulServiceGroup->AddRef();
            isCopyStream_ = isCopyStream;
        }
        virtual ~COperationStreamCallback(void)
        {
            WriteNoise(TraceSubComponentStatefulServiceGroupOperationStreams, "this={0} - dtor", this);

            statefulServiceGroup_->Release();
        }

        BEGIN_COM_INTERFACE_LIST(COperationStreamCallback)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationCallback)
            COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
        END_COM_INTERFACE_LIST()
        //
        // IFabricAsyncOperationCallback methods.
        //
        void STDMETHODCALLTYPE Invoke(/* [in] */ IFabricAsyncOperationContext* context)
        {
            ASSERT_IF(NULL == context, "Unexpected context");
            ASSERT_IF(NULL == statefulServiceGroup_, "Unexpected service group");
            
            if (!context->CompletedSynchronously())
            {
                //
                // Based on the type of stream operating on, complete copy or replication operation.
                //
                HRESULT hr = statefulServiceGroup_->CompleteStreamOperation(context, isCopyStream_);

                //
                // Check if the stream completed (last operation in the stream was seen). If so, exit.
                //
                if (HR_STOP_OPERATION_PUMP == hr)
                {
                    return;
                }

                //
                // Continue draining the stream (pick up the next operation).
                //
                statefulServiceGroup_->DrainOperationStream(isCopyStream_);
            }
        }
    
    protected:
        //
        // Service group operating on.
        //
        CStatefulServiceGroup* const statefulServiceGroup_;
        //
        // Distinguishes between copy and replication streams.
        //
        bool isCopyStream_;
    };

    //
    // Serialization class used to copy current atomic groups to newly built replicas.
    //
    class AtomicGroupCopyState : public Serialization::FabricSerializable
    {
    public:
        AtomicGroupCopyState()
        {
            lastCommittedLSN = -1;
            epochDataLossNumber = -1;
            epochConfigurationNumber = -1;
        }

    public:
        //
        // This is the service group's last committed LSN.
        //
        LONGLONG lastCommittedLSN;
        //
        // The current epoch of the primary has to be copied to the newly built replica. If that is not done,
        // one cannot distinguish between UpdateEpoch calls that should rollback atomic groups and the 
        // ones that should not.
        //
        LONGLONG epochDataLossNumber;
        LONGLONG epochConfigurationNumber;
        //
        // The atomic groups.
        //
        std::map<FABRIC_ATOMIC_GROUP_ID, AtomicGroupState> atomicGroups;
        
        FABRIC_FIELDS_04(lastCommittedLSN, epochDataLossNumber, epochConfigurationNumber, atomicGroups);
    };

    //
    // Operation data implementation used by the atomic group state enumerator.
    //
    class CAtomicGroupStateOperationData : 
        public IFabricOperationData, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CAtomicGroupStateOperationData)
    
    public:
        //
        // Constructor/Destructor.
        //
        CAtomicGroupStateOperationData(void);
        virtual ~CAtomicGroupStateOperationData(void);
    
        BEGIN_COM_INTERFACE_LIST(CAtomicGroupStateOperationData)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationData)
            COM_INTERFACE_ITEM(IID_IFabricOperationData, IFabricOperationData)
        END_COM_INTERFACE_LIST()
        //
        // IFabricOperationData methods.
        //
        STDMETHOD(GetData)(/* [out] */ ULONG* count, /* [out] */ const FABRIC_OPERATION_DATA_BUFFER** buffers);
        
        //
        // Initialization for this operation data.
        //
        STDMETHOD(FinalConstruct)(/* [in] */ const AtomicGroupCopyState& atomicGroupCopyState);
        
    protected:
        std::vector<std::byte> buffer_;
        FABRIC_OPERATION_DATA_BUFFER replicaBuffer_;
    };

    //
    // Atomic group state enumerator.
    //
    class CAtomicGroupStateOperationDataAsyncEnumerator : 
        public IFabricOperationDataStream, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CAtomicGroupStateOperationDataAsyncEnumerator)

    public:
        //
        // Constructor/Destructor.
        //
        CAtomicGroupStateOperationDataAsyncEnumerator();
        virtual ~CAtomicGroupStateOperationDataAsyncEnumerator(void);
        
        BEGIN_COM_INTERFACE_LIST(CAtomicGroupStateOperationDataAsyncEnumerator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
            COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
        END_COM_INTERFACE_LIST()
        //
        // IFabricOperationDataStream methods.
        //
        STDMETHOD(BeginGetNext)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndGetNext)( 
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricOperationData** operationData
            );
        //
        // Initialization/Cleanup.
        //
        STDMETHOD(FinalConstruct)(/* [in] */ const AtomicGroupCopyState& atomicGroupCopyState);
        STDMETHOD(FinalDestruct)(void) { return S_OK; }

    private: 
        CAtomicGroupStateOperationData* operationData_;
        bool done_;
    };

    //
    // This is the copy context that dispatches copy context operations to the primary
    // in the case of persisted services false progress detection.
    //
    class CCopyContextStreamDispatcher :
        public IFabricAsyncOperationCallback,
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CCopyContextStreamDispatcher)

    public:
        //
        // Constructor/Destructor.
        //
        CCopyContextStreamDispatcher(
            /* [in] */ Common::Guid const & serviceGroupGuid,
            /* [in] */ IFabricOperationDataStream* systemCopyContextEnumerator,
            /* [in] */ std::map<Common::Guid, COperationDataStream*> & serviceCopyContextEnumerators);
        virtual ~CCopyContextStreamDispatcher();

        BEGIN_COM_INTERFACE_LIST(CCopyContextStreamDispatcher)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationCallback)
            COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
        END_COM_INTERFACE_LIST()

        //
        // IFabricAsyncOperationCallback method.
        //
        void STDMETHODCALLTYPE Invoke(
            /* [in] */ IFabricAsyncOperationContext* context
            );

        //
        // Additional methods
        //
        HRESULT Dispatch();

        HRESULT FinishDispatch(HRESULT errorCode);

    protected:
        HRESULT DispatchOperationData(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ BOOLEAN* isLast);
        
    private:
        Common::Guid serviceGroupGuid_;
        IFabricOperationDataStream* systemCopyContextEnumerator_;
        std::map<Common::Guid, COperationDataStream*> serviceCopyContextEnumerators_;
    };

    class CStatefulCompositeUndoProgressOperation : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatefulCompositeUndoProgressOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeUndoProgressOperation( /* [in][optional] */ CBaseAsyncOperation* parent, /* [in] */ FABRIC_PARTITION_ID partitionId);
        virtual ~CStatefulCompositeUndoProgressOperation(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Additional methods.
        //
        HRESULT Register(/* [in] */ CStatefulServiceUnit* statefulServiceUnit);

    private:
        std::vector<CStatefulServiceUnit*> statefulServiceUnits_;
    };

    class COperationDataAsyncEnumeratorWrapper :
        public IFabricOperationDataStream, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>

    {
        DENY_COPY(COperationDataAsyncEnumeratorWrapper);

    public:
        //
        // Constructor/Destructor.
        //
        COperationDataAsyncEnumeratorWrapper(IFabricOperationDataStream* enumerator);

        virtual ~COperationDataAsyncEnumeratorWrapper(void);

        BEGIN_COM_INTERFACE_LIST(COperationDataAsyncEnumeratorWrapper)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
            COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
        END_COM_INTERFACE_LIST()

        //
        // IFabricOperationDataStream methods.
        //
        STDMETHOD(BeginGetNext)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );

        STDMETHOD(EndGetNext)( 
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricOperationData** operationData
            );

    private:
        IFabricOperationDataStream* inner_;
    };
}

DEFINE_USER_MAP_UTILITY(Common::Guid, ServiceGroup::ParticipantState);
DEFINE_USER_MAP_UTILITY(FABRIC_ATOMIC_GROUP_ID, ServiceGroup::AtomicGroupState);
