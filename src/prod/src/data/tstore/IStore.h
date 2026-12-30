// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        template<typename TKey, typename TValue>
        struct IStore
        {
            K_SHARED_INTERFACE(IStore)
            
        public:

            virtual bool CreateOrFindTransaction(
                /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                /* [out] */ KSharedPtr<IStoreTransaction<TKey, TValue>>& result) = 0;

            virtual ktl::Awaitable<void> AddAsync(
                /* [in] */ IStoreTransaction<TKey, TValue>& storeTransaction,
                /* [in] */ TKey key,
                /* [in] */ TValue value,
                /* [in] */ Common::TimeSpan timeout, // If less than 0, then assumes infinite timeout
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;
            
            virtual ktl::Awaitable<bool> ConditionalUpdateAsync(
                /* [in] */ IStoreTransaction<TKey, TValue>& storeTransaction,
                /* [in] */ TKey key,
                /* [in] */ TValue value,
                /* [in] */ Common::TimeSpan timeout, // If less than 0, then assumes infinite timeout
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][optional] */ std::int64_t conditionalVersion = -1) = 0;
            
            virtual ktl::Awaitable<bool> ConditionalRemoveAsync(
                /* [in] */ IStoreTransaction<TKey, TValue>& storeTransaction,
                /* [in] */ TKey key,
                /* [in] */ Common::TimeSpan timeout, // If less than 0, then assumes infinite timeout
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][optional] */ std::int64_t conditionalVersion = -1) = 0;
            
            virtual ktl::Awaitable<bool> ConditionalGetAsync(
                /* [in] */ IStoreTransaction<TKey, TValue>& storeTransaction,
                /* [in] */ TKey key,
                /* [in] */ Common::TimeSpan timeout,
                /* [out] */ KeyValuePair<std::int64_t, TValue>& value,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            virtual ktl::Awaitable<bool> ContainsKeyAsync(
                /* [in] */ IStoreTransaction<TKey, TValue>& storeTransaction,
                /* [in] */ TKey key,
                /* [in] */ Common::TimeSpan timeout, // If less than 0, then assumes infinite timeout
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

            virtual ktl::Awaitable<KSharedPtr<Utilities::IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>>> CreateEnumeratorAsync(
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ ReadMode readMode=ReadMode::ReadValue) = 0;

            virtual ktl::Awaitable<KSharedPtr<Utilities::IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>>> CreateEnumeratorAsync(
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ TKey firstKey,
                /* [in] */ bool useFirstKey,
                /* [in] */ TKey lastKey,
                /* [in] */ bool useLastKey,
                /* [in] */ ReadMode readMode=ReadMode::ReadValue) = 0;

            virtual ktl::Awaitable<KSharedPtr<Data::IEnumerator<TKey>>> CreateKeyEnumeratorAsync(
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction) = 0;

            virtual ktl::Awaitable<KSharedPtr<Data::IEnumerator<TKey>>> CreateKeyEnumeratorAsync(
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ TKey firstKey) = 0;

            virtual ktl::Awaitable<KSharedPtr<Data::IEnumerator<TKey>>> CreateKeyEnumeratorAsync(
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ TKey firstKey,
                /* [in] */ TKey lastKey) = 0;
            
            // Gets the BEST EFFORT number of items in the store at the moment the property was accessed
            // This property does not have transactional semantics
            __declspec(property(get = get_Count)) std::int64_t Count;
            virtual std::int64_t get_Count() const = 0;

            __declspec(property(get = get_DictionaryChangeHandler, put = set_DictionaryChangeHandler)) KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> DictionaryChangeHandlerSPtr;
            virtual KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> get_DictionaryChangeHandler() const = 0;
            virtual void set_DictionaryChangeHandler(KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> dictionaryChangeHandlerSPtr) = 0;

            __declspec(property(get = get_DictionaryChangeHandlerMask, put = set_DictionaryChangeHandlerMask)) DictionaryChangeEventMask::Enum DictionaryChangeHandlerMask;
            virtual DictionaryChangeEventMask::Enum get_DictionaryChangeHandlerMask() const = 0;
            virtual void set_DictionaryChangeHandlerMask(DictionaryChangeEventMask::Enum mask) = 0;

            __declspec(property(get = get_CacheThresholdInMB, put = set_CacheThresholdInMB)) std::int64_t CacheThresholdInMB;
            virtual std::int64_t get_CacheThresholdInMB() const = 0;
            virtual void set_CacheThresholdInMB(/* [in] */ std::int64_t sizeInMegabytes) = 0;

            __declspec(property(get = get_Allocator)) KAllocator Allocator;
            virtual KAllocator& get_Allocator() const = 0;
        };
    }
}
