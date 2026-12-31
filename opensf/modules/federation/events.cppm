// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstdint>
#include "Common/ComponentImports.h"
#include "Common/TraceEventMacros.h"

namespace Transport { class MessageId; }
namespace Federation
{
    struct NodeId;
    struct NodeInstance;
    class VoteEntry;
    class VoteManager;
}

export module opensf.federation.events;
import std;

export namespace Federation
{
    class SiteNodeEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, std::uint64_t> LeaseFailed;
        Common::TraceEventWriter<std::wstring, std::uint64_t> NeighborhoodLost;
        Common::TraceEventWriter<std::wstring> NeighborhoodChanged;
        Common::TraceEventWriter<std::wstring> RoutingTokenChanged;
        Common::TraceEventWriter<std::wstring, std::uint64_t> GlobalLeaseQuorumLost;
        Common::TraceEventWriter<std::wstring, std::uint64_t> RestartInstance;

        SiteNodeEventSource();

        static Common::Global<SiteNodeEventSource> Events;
    };

    class ArbitrationEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, std::uint64_t, std::wstring, std::uint64_t, std::wstring, std::int64_t, std::int64_t, std::string> Failure;

        ArbitrationEventSource();

        static Common::Global<ArbitrationEventSource> Events;
    };

    class VoteManagerEventSource
    {
    public:
        Common::TraceEventWriter<Federation::NodeId, Federation::VoteManager, std::int64_t> UpdateGlobalTickets;
        Common::TraceEventWriter<Federation::NodeId, std::wstring, int, std::int64_t> TTL;
        Common::TraceEventWriter<std::wstring, Common::TimeSpan, std::int64_t, Common::TimeSpan, Common::TimeSpan> InvalidLowerTimeRange;
        Common::TraceEventWriter<std::wstring, Common::TimeSpan, std::int64_t, Common::TimeSpan, Common::TimeSpan> InvalidUpperTimeRange;
        Common::TraceEventWriter<std::uint16_t, Common::StringLiteral, std::vector<std::unique_ptr<Federation::VoteEntry>>> VoteManager;
        Common::TraceEventWriter<std::uint16_t, Federation::NodeId, Federation::NodeId, bool, std::wstring, std::int64_t> VoteEntry;

        VoteManagerEventSource();

        static Common::Global<VoteManagerEventSource> Events;
    };

    class VoteProxyEventSource
    {
    public:
        Common::TraceEventWriter<Federation::NodeId, Common::DateTime, Common::DateTime, Common::DateTime> VoteOwnerDataRead;
        Common::TraceEventWriter<Federation::NodeId, Common::DateTime, Common::DateTime, Common::DateTime, std::int64_t> VoteOwnerDataWrite;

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
        Common::TraceEventWriter<std::wstring, std::wstring, NodeInstance, Transport::MessageId, bool, std::uint32_t> Send;
        Common::TraceEventWriter<std::wstring, std::wstring, NodeInstance, Transport::MessageId, bool, std::uint32_t> Receive;

        PointToPointEventSource();
    };
}
