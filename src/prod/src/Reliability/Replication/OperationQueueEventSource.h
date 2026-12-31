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
        #define DECLARE_OQ_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name
        #define OQ_STRUCTURED_TRACE(trace_name, trace_id, trace_level, ...) \
            trace_name( \
                Common::TraceTaskCodes::OperationQueue, \
                trace_id, \
                #trace_name, \
                Common::LogLevel::trace_level, \
                __VA_ARGS__)

        class OperationQueueEventSource
        {
        public:
            DECLARE_OQ_STRUCTURED_TRACE(Ctor, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Dtor, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Duplicate, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(DuplicateBatch, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(QueueFull, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(QueueMemoryFull, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Enqueue, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, int, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(EnqueueBatch, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Resize, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Complete, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Commit, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(ResetHead, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(UpdateCommitBack, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(UpdateCompleteBack, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(UpdateCompleteFront, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Skip, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Query, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(CancelOp, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Remove, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(CompleteLess, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(Gap, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::wstring);
            DECLARE_OQ_STRUCTURED_TRACE(ShrinkError, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t);
            DECLARE_OQ_STRUCTURED_TRACE(DiscardPendingOps, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(OperationCommit, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(OperationComplete, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(OperationCleanup, std::int64_t, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(OperationAck, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(OperationAckCallback, Common::Guid, std::wstring, std::int64_t);
            DECLARE_OQ_STRUCTURED_TRACE(CompleteAckGap, Common::Guid, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
                        
            OperationQueueEventSource();

            static Common::Global<OperationQueueEventSource> Events;

        }; // end OperationQueueEventSource

    } // end namespace ReplicationComponent
} // end namespace Reliability
