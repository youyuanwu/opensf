// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class FTEventSource
        {
        public:

            Common::TraceEventWriter<Common::Guid, uint16> FTProcessing;
            Common::TraceEventWriter<Common::Guid> FTLockFailure;
            
            Common::TraceEventWriter<Common::Guid, int64, Federation::NodeId> BuildReplicaSuccess;
            Common::TraceEventWriter<Common::Guid, int64, Federation::NodeId, Common::ErrorCode> BuildReplicaFailure;
            
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, int32, int64, int64 > FTUpdateBackground;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, int32, int64, int64 > FTUpdateBackgroundNoise;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, FailoverUnit, std::vector<StateMachineActionUPtr>, int32, int64, int64> FTUpdateBackgroundWithOld;
            Common::TraceEventWriter<Common::Guid> FTUpdateInBuildQuorumLossRebuild;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateDataLossRebuild;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateNodeStateRemoved;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, FailoverUnit> FTUpdateNodeStateRemovedWithOld;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateRecover;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, FailoverUnit> FTUpdateRecoverWithOld;
            Common::TraceEventWriter<Common::Guid, FailoverUnitInfo, bool> FTReplicaUpdateReceive;
            Common::TraceEventWriter<Common::Guid, Federation::NodeInstance> FTReplicaUpdateProcess;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateGFUMTransfer;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateReplicaDown;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, FailoverUnit> FTUpdateReplicaDownWithOld;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTUpdateRebuildComplete;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTState;
            Common::TraceEventWriter<std::wstring, std::wstring> FTStateAdmin;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, int32> FTAction;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, int32> FTActionDca;
            Common::TraceEventWriter<Common::Guid, std::wstring, Common::TraceCorrelatedEventBase> FTMessageProcessing;
            Common::TraceEventWriter<std::wstring, std::wstring, Federation::NodeId, int64, Common::TraceCorrelatedEventBase> FTMessageSend;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumLoss;
            Common::TraceEventWriter<std::wstring, std::wstring> FTQuorumLossAdmin;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumLossDuringDelete;
            Common::TraceEventWriter<std::wstring, std::wstring> FTQuorumLossDuringDeleteAdmin;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumRestored;
            Common::TraceEventWriter<std::wstring> FTInBuildQuorumLoss;
            Common::TraceEventWriter<Common::Guid, Epoch> FTDataLoss;
            Common::TraceEventWriter<Common::Guid, std::wstring, Federation::NodeId, int64, Common::TraceCorrelatedEventBase> FTMessageIgnore;

            Common::TraceEventWriter<std::wstring, uint64, std::wstring, std::wstring> ReconfigurationStarted;
            Common::TraceEventWriter<std::wstring, uint64, std::wstring, std::wstring> ReconfigurationCompleted;
            Common::TraceEventWriter<std::wstring, uint64, std::wstring> ServiceLocationUpdated;
            Common::TraceEventWriter<std::wstring, uint64> PartitionDeleted;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, Common::ErrorCode> FTUpdateFailureError;
            Common::TraceEventWriter<Common::Guid> FTUpdateFailureBecauseAlreadyDeleted;

            FTEventSource(Common::TraceTaskCodes::Enum id);

            void TraceFTUpdateBackground(
                LockedFailoverUnitPtr & failoverUnit,
                std::vector<StateMachineActionUPtr> const & actions,
                int replicaDifference,
                int64 commitDuration,
                int64 plbDuration) const;

            void TraceFTUpdateNodeStateRemoved(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTUpdateRecover(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTUpdateReplicaDown(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTAction(FailoverUnit const& failoverUnit, std::vector<StateMachineActionUPtr> const& actions, int32 replicaDifference) const;

        };
    }
}
