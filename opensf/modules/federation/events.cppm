// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/DateTime.h"
#include "Common/TimeSpan.h"
#include "Common/TraceEventWriter.h"

namespace Transport { class MessageId; }
namespace Federation
{
    struct NodeId;
    struct NodeInstance;
    class VoteEntry;
    class VoteManager;
}

export module opensf.federation.events;

export namespace Federation
{
    class SiteNodeEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, uint64> LeaseFailed;
        Common::TraceEventWriter<std::wstring, uint64> NeighborhoodLost;
        Common::TraceEventWriter<std::wstring> NeighborhoodChanged;
        Common::TraceEventWriter<std::wstring> RoutingTokenChanged;
        Common::TraceEventWriter<std::wstring, uint64> GlobalLeaseQuorumLost;
        Common::TraceEventWriter<std::wstring, uint64> RestartInstance;

        SiteNodeEventSource();

        static Common::Global<SiteNodeEventSource> Events;
    };

    class ArbitrationEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, uint64, std::wstring, uint64, std::wstring, int64, int64, std::string> Failure;

        ArbitrationEventSource();

        static Common::Global<ArbitrationEventSource> Events;
    };

    class VoteManagerEventSource
    {
    public:
        Common::TraceEventWriter<Federation::NodeId, Federation::VoteManager, int64> UpdateGlobalTickets;
        Common::TraceEventWriter<Federation::NodeId, std::wstring, int, int64> TTL;
        Common::TraceEventWriter<std::wstring, Common::TimeSpan, int64, Common::TimeSpan, Common::TimeSpan> InvalidLowerTimeRange;
        Common::TraceEventWriter<std::wstring, Common::TimeSpan, int64, Common::TimeSpan, Common::TimeSpan> InvalidUpperTimeRange;
        Common::TraceEventWriter<uint16, Common::StringLiteral, std::vector<std::unique_ptr<Federation::VoteEntry>>> VoteManager;
        Common::TraceEventWriter<uint16, Federation::NodeId, Federation::NodeId, bool, std::wstring, int64> VoteEntry;

        VoteManagerEventSource();

        static Common::Global<VoteManagerEventSource> Events;
    };

    class VoteProxyEventSource
    {
    public:
        Common::TraceEventWriter<Federation::NodeId, Common::DateTime, Common::DateTime, Common::DateTime> VoteOwnerDataRead;
        Common::TraceEventWriter<Federation::NodeId, Common::DateTime, Common::DateTime, Common::DateTime, int64> VoteOwnerDataWrite;

    public:
        VoteProxyEventSource();

        static Common::Global<VoteProxyEventSource> Events;
    };

    class BroadcastEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, Transport::MessageId, Federation::NodeInstance, Federation::NodeInstance> ForwardToSuccessor;
        Common::TraceEventWriter<std::wstring, Transport::MessageId, Federation::NodeInstance, Federation::NodeInstance> ForwardToPredecessor;
        Common::TraceEventWriter<std::wstring, Transport::MessageId, Federation::NodeId, std::wstring> ForwardToRange;

    public:
        BroadcastEventSource();

        static Common::Global<BroadcastEventSource> Events;
    };

    class PointToPointEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, std::wstring, NodeInstance, Transport::MessageId, bool, uint32> Send;
        Common::TraceEventWriter<std::wstring, std::wstring, NodeInstance, Transport::MessageId, bool, uint32> Receive;

        PointToPointEventSource();
    };
}
