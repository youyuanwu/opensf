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
        class NodeEventSource
        {
        public:

            Common::TraceEventWriter<Federation::NodeId, std::uint64_t> NodeAddedToGFUM;
            Common::TraceEventWriter<Federation::NodeId, std::uint64_t> NodeRemovedFromGFUM;
            
            Common::TraceEventWriter<std::wstring, std::uint64_t> NodeUp;
            Common::TraceEventWriter<std::wstring, std::uint64_t> NodeDown;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::uint64_t, Common::DateTime> NodeUpOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::uint64_t, Common::DateTime> NodeDownOperational;
            Common::TraceEventWriter<std::wstring, std::uint64_t> NodeStateRemoved;

            Common::TraceEventWriter<std::wstring, size_t, size_t, FailoverUnitId, bool> DeactivateNodeStatus;
            Common::TraceEventWriter<Federation::NodeId, Common::ErrorCode> DeactivateNodeFailure;
            Common::TraceEventWriter<Federation::NodeId> UpdateNodeSequenceNumberStale;
            Common::TraceEventWriter<Federation::NodeId> PartitionNotificationSequenceNumberStale;

            Common::TraceEventWriter<NodeCounts> NodeCounts;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::uint64_t, std::wstring, NodeDeactivationIntent::Trace> DeactivateNodeStartOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::uint64_t, NodeDeactivationIntent::Trace, std::wstring, Common::DateTime> DeactivateNodeCompletedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring, std::wstring> NodeAddedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring, std::wstring> NodeRemovedOperational;

            NodeEventSource(Common::TraceTaskCodes::Enum id);

        };
    }
}
