// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class FTEventSource
        {
        public:

            Common::TraceEventWriter<Common::Guid, std::uint16_t> FTProcessing;
            Common::TraceEventWriter<Common::Guid> FTLockFailure;
            
            Common::TraceEventWriter<Common::Guid, std::int64_t, Federation::NodeId> BuildReplicaSuccess;
            Common::TraceEventWriter<Common::Guid, std::int64_t, Federation::NodeId, Common::ErrorCode> BuildReplicaFailure;
            
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, std::int32_t, std::int64_t, std::int64_t > FTUpdateBackground;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, std::int32_t, std::int64_t, std::int64_t > FTUpdateBackgroundNoise;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, FailoverUnit, std::vector<StateMachineActionUPtr>, std::int32_t, std::int64_t, std::int64_t> FTUpdateBackgroundWithOld;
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
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, std::int32_t> FTAction;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, std::vector<StateMachineActionUPtr>, std::int32_t> FTActionDca;
            Common::TraceEventWriter<Common::Guid, std::wstring, Common::TraceCorrelatedEventBase> FTMessageProcessing;
            Common::TraceEventWriter<std::wstring, std::wstring, Federation::NodeId, std::int64_t, Common::TraceCorrelatedEventBase> FTMessageSend;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumLoss;
            Common::TraceEventWriter<std::wstring, std::wstring> FTQuorumLossAdmin;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumLossDuringDelete;
            Common::TraceEventWriter<std::wstring, std::wstring> FTQuorumLossDuringDeleteAdmin;
            Common::TraceEventWriter<Common::Guid, FailoverUnit> FTQuorumRestored;
            Common::TraceEventWriter<std::wstring> FTInBuildQuorumLoss;
            Common::TraceEventWriter<Common::Guid, Epoch> FTDataLoss;
            Common::TraceEventWriter<Common::Guid, std::wstring, Federation::NodeId, std::int64_t, Common::TraceCorrelatedEventBase> FTMessageIgnore;

            Common::TraceEventWriter<std::wstring, std::uint64_t, std::wstring, std::wstring> ReconfigurationStarted;
            Common::TraceEventWriter<std::wstring, std::uint64_t, std::wstring, std::wstring> ReconfigurationCompleted;
            Common::TraceEventWriter<std::wstring, std::uint64_t, std::wstring> ServiceLocationUpdated;
            Common::TraceEventWriter<std::wstring, std::uint64_t> PartitionDeleted;
            Common::TraceEventWriter<Common::Guid, FailoverUnit, Common::ErrorCode> FTUpdateFailureError;
            Common::TraceEventWriter<Common::Guid> FTUpdateFailureBecauseAlreadyDeleted;

            FTEventSource(Common::TraceTaskCodes::Enum id);

            void TraceFTUpdateBackground(
                LockedFailoverUnitPtr & failoverUnit,
                std::vector<StateMachineActionUPtr> const & actions,
                int replicaDifference,
                std::int64_t commitDuration,
                std::int64_t plbDuration) const;

            void TraceFTUpdateNodeStateRemoved(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTUpdateRecover(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTUpdateReplicaDown(LockedFailoverUnitPtr & failoverUnit) const;

            void TraceFTAction(FailoverUnit const& failoverUnit, std::vector<StateMachineActionUPtr> const& actions, std::int32_t replicaDifference) const;

        };
    }
}
