// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Data
{
    namespace TStore
    {
        namespace DictionaryChangeEventMask
        {
            // Don't change these value - they need to match exactly with C API layer
            enum Enum : std::uint32_t
            {
                None = 0x0,
                Add = 0x1,
                Update = 0x2,
                Remove = 0x4,
                Clear = 0x8,
                Rebuild = 0x10,
                All = 0xffffffff
            };
        }

        template<typename TKey, typename TValue>
        struct IDictionaryChangeHandler
        {
            K_SHARED_INTERFACE(IDictionaryChangeHandler)
        public:
            virtual ktl::Awaitable<void> OnAddedAsync(
                /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                /* [in] */ TKey key,
                /* [in] */ TValue value,
                /* [in] */ std::int64_t sequenceNumber,
                /* [in] */ bool isPrimary) noexcept = 0;
            
            virtual ktl::Awaitable<void> OnUpdatedAsync(
                /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                /* [in] */ TKey key,
                /* [in] */ TValue value,
                /* [in] */ std::int64_t sequenceNumber,
                /* [in] */ bool isPrimary) noexcept = 0;

            virtual ktl::Awaitable<void> OnRemovedAsync(
                /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                /* [in] */ TKey key,
                /* [in] */ std::int64_t sequenceNumber,
                /* [in] */ bool isPrimary) noexcept = 0;

            virtual ktl::Awaitable<void> OnRebuiltAsync(/* [in] */ Utilities::IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>> & enumerableState) noexcept = 0;
        };
    }
}
