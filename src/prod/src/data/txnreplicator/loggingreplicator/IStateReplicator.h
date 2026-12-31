// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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
                /* [in] */ Utilities::OperationData const & replicationData,
                /* [out] */ std::int64_t & logicalSequenceNumber) = 0;

            virtual ktl::StatusCode GetCopyStream(/* [out] */ IOperationStream::SPtr & result) = 0;
            
            virtual ktl::StatusCode GetReplicationStream(/* [out] */ IOperationStream::SPtr & result) = 0;

            virtual std::int64_t GetMaxReplicationMessageSize() = 0;
        };
    }
}
