// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class NodeEventSource
        {
        public:

            Common::TraceEventWriter<Federation::NodeId, uint64> NodeAddedToGFUM;
            Common::TraceEventWriter<Federation::NodeId, uint64> NodeRemovedFromGFUM;
            
            Common::TraceEventWriter<std::wstring, uint64> NodeUp;
            Common::TraceEventWriter<std::wstring, uint64> NodeDown;
            Common::TraceEventWriter<Common::Guid, std::wstring, uint64, Common::DateTime> NodeUpOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, uint64, Common::DateTime> NodeDownOperational;
            Common::TraceEventWriter<std::wstring, uint64> NodeStateRemoved;

            Common::TraceEventWriter<std::wstring, size_t, size_t, FailoverUnitId, bool> DeactivateNodeStatus;
            Common::TraceEventWriter<Federation::NodeId, Common::ErrorCode> DeactivateNodeFailure;
            Common::TraceEventWriter<Federation::NodeId> UpdateNodeSequenceNumberStale;
            Common::TraceEventWriter<Federation::NodeId> PartitionNotificationSequenceNumberStale;

            Common::TraceEventWriter<NodeCounts> NodeCounts;
            Common::TraceEventWriter<Common::Guid, std::wstring, uint64, std::wstring, NodeDeactivationIntent::Trace> DeactivateNodeStartOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, uint64, NodeDeactivationIntent::Trace, std::wstring, Common::DateTime> DeactivateNodeCompletedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, uint64, std::wstring, std::wstring, std::wstring, std::wstring> NodeAddedOperational;
            Common::TraceEventWriter<Common::Guid, std::wstring, std::wstring, uint64, std::wstring, std::wstring, std::wstring, std::wstring> NodeRemovedOperational;

            NodeEventSource(Common::TraceTaskCodes::Enum id);

        };
    }
}
