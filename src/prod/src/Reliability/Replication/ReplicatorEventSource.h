// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReplicationComponent
    {
        class REInternalSettings;
        class ReliableOperationSender;
        class ReplicaManager;
        class ReplicationEndpointId;
        class ReplicationSession;
        class Replicator;
        class SecondaryReplicatorTraceInfo;
        namespace MustCatchup { class Trace; }
        namespace HealthReportType { class Trace; }

        #define DECLARE_RE_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name
        #define RE_STRUCTURED_TRACE(trace_name, trace_id, trace_level, ...) \
            trace_name( \
                Common::TraceTaskCodes::Replication, \
                trace_id, \
                #trace_name, \
                Common::LogLevel::trace_level, \
                __VA_ARGS__)

        class ReplicatorEventSource
        {
        public:
            DECLARE_RE_STRUCTURED_TRACE(ReplicationSessionTrace, std::uint16_t, ReplicationEndpointId, std::wstring, ReliableOperationSender, std::wstring, std::uint64_t, bool, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryTraceInfo, std::uint16_t, FABRIC_SEQUENCE_NUMBER, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryTraceBatchInfo, std::uint16_t, FABRIC_SEQUENCE_NUMBER, FABRIC_SEQUENCE_NUMBER, std::wstring);

            DECLARE_RE_STRUCTURED_TRACE(StateProviderUpdateEpoch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(StateProviderUpdateEpochCompleted, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(StateProviderProgress, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(StateProviderError, Common::Guid, std::wstring, std::wstring, int);

            DECLARE_RE_STRUCTURED_TRACE(ReplicatorConfigUpdate, std::uintptr_t, std::wstring, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactory, Common::Guid, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryShareTransport, Common::Guid, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryConfigError, Common::Guid, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryReplQueueSizeConfigError, Common::Guid, FABRIC_REPLICA_ID, int, int, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryCopyQueueSizeConfigError, Common::Guid, FABRIC_REPLICA_ID, int, int);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactorySecuritySettingsError, Common::Guid, FABRIC_REPLICA_ID, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryMaxMessageSizeConfigError, Common::Guid, FABRIC_REPLICA_ID, int, int, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorFactoryGeneralConfigError, Common::Guid, FABRIC_REPLICA_ID, std::wstring);

            // Replicator traces
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorOpen, Common::Guid, ReplicationEndpointId, bool);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorInvalidState, Common::Guid, Replicator, std::wstring, int);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorDropMsgNoFromHeader, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorDropMsgInvalid, Common::Guid, Replicator, std::wstring, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorDataLoss, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorDataLossStateChanged, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorChangeRole, Common::Guid, ReplicationEndpointId, int, int, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorChangeRoleInvalid, Common::Guid, ReplicationEndpointId, int, int);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorCtor, Common::Guid, ReplicationEndpointId, REInternalSettings);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorDtor, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorInvalidMessage, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(ReplicatorReportFault, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring, int);

            // Primary traces
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCtor, Common::Guid, ReplicationEndpointId, bool, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCatchUpAll, Common::Guid, ReplicationEndpointId, bool, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCatchUpQuorum, Common::Guid, ReplicationEndpointId, bool, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCatchUpQuorumWithMustCatchupReplicas, Common::Guid, ReplicationEndpointId, bool, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAckReceive, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring, /*Common::Guid,*/ std::int64_t, std::wstring); // We can leave out the guid since we have it already as the first param (10 arg limit in tuple)
            DECLARE_RE_STRUCTURED_TRACE(PrimarySendW, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, ReliableOperationSender, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimarySendBatchW, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, ReliableOperationSender, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimarySend, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::wstring, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimarySendInfo, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::wstring, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimarySendLast, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::wstring, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCCMissing, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryGetInfo, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplicateCancel, Common::Guid, ReplicationEndpointId, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplicateDone, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAbort, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAbortDone, Common::Guid, ReplicationEndpointId, int);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryPreCloseWait, Common::Guid, ReplicationEndpointId, Common::TimeSpan);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryPreCloseWaitDone, Common::Guid, ReplicationEndpointId, Common::ErrorCode);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryPendingReplicateOperationsCompleted, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryClose, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCloseDone, Common::Guid, ReplicationEndpointId, int);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryRemoveReplica, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAddIdleError, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryPromoteIdle, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryUpdateReplQueue, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryMissingReplicas, Common::Guid, ReplicationEndpointId, std::uint64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplicate, Common::Guid, ReplicationEndpointId, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplicateBatch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAddSessionInitialRepl, Common::Guid, ReplicationEndpointId, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryUpdateEpoch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryUpdateCatchUpConfig, Common::Guid, ReplicationEndpointId, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryUpdateCurrentConfig, Common::Guid, ReplicationEndpointId, std::uint64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplMgrClosed, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryDtor, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryStartCopy, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAllCCReceived, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReceiveCC, Common::Guid, ReplicationEndpointId, std::int64_t, std::wstring, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReceiveCCNotPersisted, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCCEnqueueWithoutDispatch, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryQueueFull, Common::Guid, ReplicationEndpointId, ReplicaManager, FABRIC_SEQUENCE_NUMBER);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryDropMsgDueToIncarnationId, Common::Guid, ReplicationEndpointId, std::wstring, Common::Guid, Common::Guid);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCopySessionEstablished, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, Common::Guid, int);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryIdleDoesNotExist, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryConfiguration, Common::Guid, ReplicationEndpointId, ReplicaManager, FABRIC_SEQUENCE_NUMBER, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryMissingOperations, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCatchUpError, Common::Guid, ReplicationEndpointId, int);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryAckProcess, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::int64_t, std::int64_t, bool, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryReplicateFailed, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCleanupQueueDueToSlowIdle, Common::Guid, ReplicationEndpointId, std::int64_t, unsigned int, unsigned int, bool);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryMustCatchupUpdated, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, MustCatchup::Trace, MustCatchup::Trace, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryDemoteOperationQueueCount, Common::Guid, ReplicationEndpointId, std::uint64_t, std::int64_t, FABRIC_SEQUENCE_NUMBER, FABRIC_SEQUENCE_NUMBER);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryDemoteOperationQueueMemory, Common::Guid, ReplicationEndpointId, std::uint64_t, std::int64_t, FABRIC_SEQUENCE_NUMBER, FABRIC_SEQUENCE_NUMBER);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryFaultedSlowSecondary, Common::Guid, ReplicationEndpointId, ReplicationSession, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(PrimaryCleanupQueueDueToSlowSecondary, Common::Guid, ReplicationEndpointId, std::int64_t, unsigned int, unsigned int, bool);
            
            // ReliableOperationSender traces
            DECLARE_RE_STRUCTURED_TRACE(OpSenderOpen, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderAddOps, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderAddOp, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderAddBatchOp, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderRemoveOps, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderRemoveOpsEmpty, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderRemoveOpsNothingRemoved, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderNotActive, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderSend, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderTimer, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, bool);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderAck, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(OpSenderClose, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t);
            
            // Secondary Replicator traces
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCtor, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, Common::Guid);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCtorInitial, Common::Guid, ReplicationEndpointId, std::wstring, Common::Guid);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryGetInfo, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryNotActive, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDtor, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryReceive, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryReceiveBatch, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryEnqueueWithoutDispatch, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryAllCopyReceived, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryClose, Common::Guid, ReplicationEndpointId, bool, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDrainDispatchQueue, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDrainDispatchQueueDone, Common::Guid, ReplicationEndpointId, std::wstring, int, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryGetLastOp, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryUpdateEpochError, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryUpdateEpoch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDispatch, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryWaitForAcks, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryWaitForAcksDone, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryAllCopyAcked, Common::Guid, ReplicationEndpointId, bool, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondarySendCC, Common::Guid, ReplicationEndpointId, std::int64_t, bool, Common::Guid, std::uint32_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDropMsgDueToReplicaId, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDropMsgDueToEpoch, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDropMsgPrimaryAddress, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring, ReplicationEndpointId, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDropMsgDueToNoStartCopyEpoch, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryTempQueueError, Common::Guid, ReplicationEndpointId, std::int64_t, int);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryTempQueueDiscard, Common::Guid, ReplicationEndpointId, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCopyOperationCompletedInOtherThread, Common::Guid, ReplicationEndpointId, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryDropMsgDueToIncarnationId, Common::Guid, ReplicationEndpointId, std::wstring, Common::Guid, Common::Guid);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryReplDispatchCallback, Common::Guid, ReplicationEndpointId, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCloseDispatchQueues, Common::Guid, ReplicationEndpointId, bool, bool);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryEOSOperation, Common::Guid, ReplicationEndpointId, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondarySendAcknowledgement, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, int, Common::Guid, std::uint32_t, std::vector<SecondaryReplicatorTraceInfo>, std::vector<SecondaryReplicatorTraceInfo>);
            DECLARE_RE_STRUCTURED_TRACE(SecondarySendVerboseAcknowledgement, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, int, Common::Guid, std::uint32_t, std::vector<SecondaryReplicatorTraceInfo>, std::vector<SecondaryReplicatorTraceInfo>, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryUpdatePrimaryAddress, Common::Guid, ReplicationEndpointId, std::wstring, ReplicationEndpointId, std::wstring, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryUpdateMinEpoch, Common::Guid, ReplicationEndpointId, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryEstablishMinAndStartCopyEpoch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryEstablishStateProviderEpoch, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCCAckReceived, Common::Guid, ReplicationEndpointId, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(SecondaryCCAckMissingCopySender, Common::Guid, ReplicationEndpointId);

            // Copy sender traces
            DECLARE_RE_STRUCTURED_TRACE(CopySenderReplDone, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderDone, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderStopGetNext, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderBeginCopy, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderEndCopy, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, int);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderOnLastEnumOp, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderUpdateLastReplicationLSN, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::int64_t);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderDisableBuildCompletion, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderDisableBuildCompletionFailed, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(CopySenderBuildSucceededAfterBeingDisabled, Common::Guid, ReplicationEndpointId, FABRIC_REPLICA_ID, std::wstring, std::wstring);
                        
            // Ack sender traces
            DECLARE_RE_STRUCTURED_TRACE(AckSenderPolicy, Common::Guid, ReplicationEndpointId, bool);
            DECLARE_RE_STRUCTURED_TRACE(AckSenderNotActive, Common::Guid, ReplicationEndpointId);
            DECLARE_RE_STRUCTURED_TRACE(AckSenderForceSend, Common::Guid, ReplicationEndpointId);

            // Transport traces
            DECLARE_RE_STRUCTURED_TRACE(TransportRegister, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(TransportUnregister, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(TransportStart, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(TransportStop, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(TransportMsgCallback, std::wstring, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(TransportMsgBatchCallback, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(TransportSendMessage, std::wstring, std::wstring, int);
            DECLARE_RE_STRUCTURED_TRACE(TransportConfig, std::wstring, std::wstring, std::uint64_t);
            DECLARE_RE_STRUCTURED_TRACE(TransportSendCopyOperation, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ReplicationHeaderMissing, std::wstring);

            // Operation stream
            DECLARE_RE_STRUCTURED_TRACE(OperationStreamCtor, Common::Guid, ReplicationEndpointId, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(OperationStreamDtor, Common::Guid, ReplicationEndpointId, std::wstring);
            
            // Health reporting
            DECLARE_RE_STRUCTURED_TRACE(BatchedHealthReporterCtor, Common::Guid, ReplicationEndpointId, HealthReportType::Trace, Common::TimeSpan);
            DECLARE_RE_STRUCTURED_TRACE(BatchedHealthReporterStateChange, Common::Guid, ReplicationEndpointId, HealthReportType::Trace, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(BatchedHealthReporterSend, Common::Guid, ReplicationEndpointId, std::wstring, FABRIC_SEQUENCE_NUMBER, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(BatchedHealthReporterClose, Common::Guid, ReplicationEndpointId, HealthReportType::Trace);
            DECLARE_RE_STRUCTURED_TRACE(BatchedHealthReporterSendWarning, Common::Guid, ReplicationEndpointId, std::wstring, FABRIC_SEQUENCE_NUMBER, std::wstring, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ApiMonitoringSend, Common::Guid, ReplicationEndpointId, std::wstring, FABRIC_SEQUENCE_NUMBER, std::wstring);
            DECLARE_RE_STRUCTURED_TRACE(ApiMonitoringSendWarning, Common::Guid, ReplicationEndpointId, std::wstring, FABRIC_SEQUENCE_NUMBER, std::wstring);

            ReplicatorEventSource();

            static Common::Global<ReplicatorEventSource> Events;
        }; // end ReplicatorEventSource

    } // end namespace ReplicationComponent
} // end namespace Reliability
