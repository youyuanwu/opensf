// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        // Interface to talk to the V1 Replicator
        struct IStateReplicator
        {
            K_SHARED_INTERFACE(IStateReplicator)

        public:

            // Replicates a log record operation data represented by the replicationData parameter.
            // Return value of null indicates not enough resources to allocate
            virtual  TxnReplicator::CompletionTask::SPtr ReplicateAsync(
                Utilities::OperationData const & replicationData,
                std::int64_t & logicalSequenceNumber) = 0;

            virtual ktl::StatusCode GetCopyStream(IOperationStream::SPtr & result) = 0;
            
            virtual ktl::StatusCode GetReplicationStream(IOperationStream::SPtr & result) = 0;

            virtual int64 GetMaxReplicationMessageSize() = 0;
        };
    }
}
