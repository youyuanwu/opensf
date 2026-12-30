// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Collections
    {
        template<typename TValue>
        struct IReliableConcurrentQueue
        {
            K_SHARED_INTERFACE(IReliableConcurrentQueue)

        public:
            virtual ktl::Awaitable<void> EnqueueAsync(
                /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                /* [in] */ TValue value,
                /* [in] */ Common::TimeSpan timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            virtual ktl::Awaitable<bool> TryDequeueAsync(
                /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                /* [out] */ TValue& value,
                /* [in] */ Common::TimeSpan timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            // Call it GetQueueCount to avoid conflicting with IStore (trigger ambiguity failure everywhere)
            virtual std::int64_t GetQueueCount() const = 0;
        };
    }
}
