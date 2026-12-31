// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Federation
{
    class VoteManager : public Common::TextTraceComponent<Common::TraceTaskCodes::VoteManager>
    {
        DENY_COPY(VoteManager);
        friend class VoteManagerStateMachineTests;
    public:
        VoteManager(SiteNode & siteNode);

        bool Initialize();
        void Start();
        void Stop();

        void UpdateGlobalTickets(/* [in] */ Transport::Message & message, NodeInstance const & from);
        bool UpdateGlobalTickets(GlobalLease & globalLease, NodeInstance const & from);
        void GenerateGlobalLease(std::vector<VoteTicket> & tickets);
        GlobalLease GenerateGlobalLease(NodeInstance const & target);
        Common::TimeSpan GetDelta(NodeInstance const & target);

        int GetGlobalLeaseLevel() const;
        bool IsGlobalLeaseAbandoned() const;

        bool CheckGapRecovery(NodeIdRange const & range, std::vector<NodeId> & pendingVotes);

        void VotePingHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void VotePingReplyHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void VoteTransferRequestHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void VoteTransferReplyHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void VoteRenewRequestHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void VoteRenewReplyHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void DelayedArbitrateReplyHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void ArbitrateOneWayMessageHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);

        void ArbitrateRequestHandler(/* [in] */ Transport::Message & message, RequestReceiverContext & requestReceiverContext);
        void TicketGapRequestHandler(/* [in] */ Transport::Message & message, RequestReceiverContext & requestReceiverContext);

        void OnRoutingTokenChanged();

        void Arbitrate(
            LeaseWrapper::LeaseAgentInstance const & local,
            LeaseWrapper::LeaseAgentInstance const & remote,
            Common::TimeSpan remoteTTL,
            Common::TimeSpan historyNeeded,
            std::int64_t monitorLeaseInstance,
            std::int64_t subjectLeaseInstance,
            std::int64_t extraData,
            ArbitrationType::Enum type);

        void RemoveArbitrationOperation(ArbitrationOperationSPtr const & operation);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        void WriteToEtw(std::uint16_t contextSequenceId) const;

        int GetSeedNodes(std::vector<NodeId> & seedNodes) const;

        static bool IsSeedNode(NodeId nodeId, std::wstring const & ringName);

    private:
        enum GlobalLeaseState
        {
            GlobalLeaseValid,
            GlobalLeaseExpired,
            GlobalLeaseAbandoned,
        };

        struct DeltaTableEntry
        {
            DeltaTableEntry(std::int64_t instance, Common::TimeSpan delta, Common::StopwatchTime now)
                : Instance(instance), Delta(delta), LastUpdated(now)
            {
            }

            std::uint64_t Instance;
            Common::TimeSpan Delta;
            Common::StopwatchTime LastUpdated;
        };

        bool AddVote(VoteEntryUPtr && vote, bool isUpdate);
        void RemoveVote(NodeId voteId);
        VoteEntry* GetVote(NodeId voteId) const;

        int GetSeedNodesCallerHoldingLock(std::vector<NodeId> & seedNodes) const;

        void CompleteBootstrap(bool notifySeedNodes);

        bool OnMessageReceived(NodeInstance const & from);

        void OnGlobalLeaseLost();

        void ConvertSuperTickets();

        void PrepareTicketsForTransfer(VoteRequest const & request, /* [out] */ std::vector<TicketTransfer> & transfers, /* [in] */ NodeInstance const & destination);
        void AcceptTransferredTickets(std::vector<TicketTransfer> tickets, /* [in] */ NodeInstance const & from);

        void UpdateGlobalLeaseExpirationCallerHoldingLock();
        void WriteGlobalLeaseExpirationToLeaseAgentCallerHoldingLock();

        void InternalGenerateGlobalLease(std::vector<VoteTicket> & tickets);
        Common::TimeSpan InternalGetDelta(NodeInstance const & target);
        bool UpdateDeltaTable(Common::StopwatchTime requestTime, Common::StopwatchTime now, NodeInstance const & from);

        bool LoadConfig(bool isUpdate);

        Common::TimeSpan CheckBootstrapState(StateMachineActionCollection & actions, NodePhase::Enum & phase);
        Common::TimeSpan CheckRoutingState(StateMachineActionCollection & actions);
        void RunStateMachine();

        SiteNode & siteNode_;
        std::vector<VoteEntryUPtr> entries_;
        std::vector<VoteEntryUPtr> staleEntries_;
        int count_;
        int quorumCount_;
        MUTABLE_RWLOCK(Federation.VoteManager, lock_);
        Common::StopwatchTime globalLeaseExpiration_;
        GlobalLeaseState globalLeaseState_;
        Common::TimerSPtr timer_;
        mutable ArbitrationTable arbitrationTable_;
        Common::StopwatchTime globalLeaseExpirationWrittenToLeaseAgent_;
        Common::HHandler configChangeHandler_;
        std::vector<ArbitrationOperationSPtr> arbitrationOperations_;
        Common::StopwatchTime lastArbitrationTime_;
        Common::StopwatchTime lastTwoWayArbitrationTime_;
        int continousArbitrations_;
        bool started_;
        std::map<NodeId, DeltaTableEntry> deltaTable_;
        Common::StopwatchTime lastDeltaTableCompact_;
    };
}
