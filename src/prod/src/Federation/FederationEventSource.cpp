// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Federation/ComponentImports.h"
#include "Federation/VoteTypes.h"

module opensf.federation.events;

static constexpr auto QueryKeywords = static_cast<Common::TraceKeywords::Enum>(
    Common::TraceKeywords::Default | Common::TraceKeywords::ForQuery);

Federation::SiteNodeEventSource::SiteNodeEventSource() :
        LeaseFailed(Common::TraceTaskCodes::SiteNode, 4, "LeaseFailed", Common::LogLevel::Error, "{0}:{1} OnLeaseFailed", "id", "instanceId"),
        NeighborhoodLost(Common::TraceTaskCodes::SiteNode, 5, "NeighborhoodLost", Common::LogLevel::Error, "{0}:{1} OnNeighborhoodLost", "id", "instanceId"),
        NeighborhoodChanged(Common::TraceTaskCodes::SiteNode, 6, "NeighborhoodChanged", Common::LogLevel::Info, "{0} OnNeighborhoodChanged", "id"),
        RoutingTokenChanged(Common::TraceTaskCodes::SiteNode, 7, "RoutingTokenChanged", Common::LogLevel::Info, "{0} OnRoutingTokenChanged", "id"),
        GlobalLeaseQuorumLost(Common::TraceTaskCodes::SiteNode, 8, "GlobalLeaseQuorumLost", Common::LogLevel::Error, "{0}:{1} OnGlobalLeaseQuorumLost", "id", "instanceId"),
        RestartInstance(Common::TraceTaskCodes::SiteNode, 9, "_Nodes_RestartInstance", Common::LogLevel::Info, Common::TraceChannelType::Debug, QueryKeywords, "Restarting new instance {1}", "id", "instanceId")
    {
    }

Federation::ArbitrationEventSource::ArbitrationEventSource() :
        Failure(Common::TraceTaskCodes::Arbitration, 4, "_incidents_Failure", Common::LogLevel::Error, Common::TraceChannelType::Debug, Common::TraceKeywords::ForQuery, "{0}:{1} arbitration with {2}:{3} failed, lease instance: {5}/{6}, type={7}", "localLeaseAgentAddress", "localLeaseAgentInstance", "remoteLeaseAgentAddress", "remoteLeaseAgentInstance", "incidentType", "monitorLeaseInstance", "subjectLeaseInstance", "arbitrationType")
    {
    }

Federation::VoteManagerEventSource::VoteManagerEventSource() :
        VoteManager(Common::TraceTaskCodes::VoteManager, 4, "VoteManager", Common::LogLevel::Info, "{1}\r\n{2}\r\n", "contextSequenceId", "tag", "entries"),
        VoteEntry(Common::TraceTaskCodes::VoteManager, 5, "VoteEntry", Common::LogLevel::Info, "{1}@{2}:{3},{4}/{5}\r\n", "contextSequenceId", "nodeId", "siteNodeId", "isAcquired", "time", "ticks"),
        InvalidLowerTimeRange(Common::TraceTaskCodes::VoteManager, 6, "_incidents_InvalidLowerTimeRange", Common::LogLevel::Warning, Common::TraceChannelType::Debug, QueryKeywords, "Trying to set lower limit to {1} on {0} with {2}:{3}/{4}", "id", "input", "epoch", "lower", "upper"),
        InvalidUpperTimeRange(Common::TraceTaskCodes::VoteManager, 7, "_incidents_InvalidUpperTimeRange", Common::LogLevel::Warning, Common::TraceChannelType::Debug, QueryKeywords, "Trying to set upper limit to {1} on {0} with {2}:{3}/{4}", "id", "input", "epoch", "lower", "upper"),
        UpdateGlobalTickets(Common::TraceTaskCodes::VoteManager, 10, "UpdateGlobalTickets_Tickets", Common::LogLevel::Info, "{0} updated global tickets: {1}, ticks={2}", "siteNodeId", "votemgr", "ticks"),
        TTL(Common::TraceTaskCodes::VoteManager, 11, "VoteManager_TTL", Common::LogLevel::Info, "{0}: globalLeaseExpiration_ updated to {1}, quorumCount_ = {2}, ticket total = {3}", "siteNodeId", "globalLeaseExpiration", "quorumCount", "expirationSize")
    {
    }

Federation::VoteProxyEventSource::VoteProxyEventSource()
        : VoteOwnerDataRead(Common::TraceTaskCodes::VoteProxy, 4, "VoteOwnerDataRead", Common::LogLevel::Info, "Value read: {0},{1},{2},{3}", "id", "expiry", "globalTicket", "superTicket"),
          VoteOwnerDataWrite(Common::TraceTaskCodes::VoteProxy, 5, "VoteOwnerDataWrite", Common::LogLevel::Info, "Value to write: {0},{1},{2},{3} seq={4}", "id", "expiry", "globalTicket", "superTicket", "seq")
    {
    }

Federation::BroadcastEventSource::BroadcastEventSource() :
        ForwardToSuccessor(Common::TraceTaskCodes::Broadcast, 4, "ForwardToSuccessor_Forward", Common::LogLevel::Info, "Broadcasting message {0} for broadcast id {1} to succ: {2} from {3}", "action", "broadcastId", "successor", "siteNode"),
        ForwardToPredecessor(Common::TraceTaskCodes::Broadcast, 5, "ForwardToPredecessor_Forward", Common::LogLevel::Info, "Broadcasting message {0} for broadcast id {1} to pred: {2} from {3}", "action", "broadcastId", "successor", "siteNode"),
        ForwardToRange(Common::TraceTaskCodes::Broadcast, 6, "ForwardToRange_Forward", Common::LogLevel::Info, "Broadcasting message {0} for broadcast id {1} to node: {2} with range {3}", "action", "broadcastid", "nodeid", "range")
    {
    }

Federation::PointToPointEventSource::PointToPointEventSource() :
        Send(
            Common::TraceTaskCodes::P2P,
            4,
            "Send",
            Common::LogLevel::Info,
            "{1} send message {0} to {2} id {3} {4} ({5})",
            "id", "site", "to", "msgId", "isReply", "retry"),
        Receive(
            Common::TraceTaskCodes::P2P,
            5,
            "Receive",
            Common::LogLevel::Info,
            "{1} receive message {0} from {2} id {3} {4} ({5})",
            "id", "site", "from", "msgId", "isReply", "retry")
    {
    }

Common::Global<Federation::SiteNodeEventSource> Federation::SiteNodeEventSource::Events = Common::make_global<Federation::SiteNodeEventSource>();
Common::Global<Federation::ArbitrationEventSource> Federation::ArbitrationEventSource::Events = Common::make_global<Federation::ArbitrationEventSource>();
Common::Global<Federation::VoteManagerEventSource> Federation::VoteManagerEventSource::Events = Common::make_global<Federation::VoteManagerEventSource>();
Common::Global<Federation::VoteProxyEventSource> Federation::VoteProxyEventSource::Events = Common::make_global<Federation::VoteProxyEventSource>();
Common::Global<Federation::BroadcastEventSource> Federation::BroadcastEventSource::Events = Common::make_global<Federation::BroadcastEventSource>();
