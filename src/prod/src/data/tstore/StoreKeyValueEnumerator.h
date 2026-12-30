// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define COMPONENTKEYENUMERATOR_TAG 'eaCK'

namespace Data
{
    namespace TStore
    {
        template<typename TKey, typename TValue>
        class StoreKeyValueEnumerator
            : public KObject<StoreKeyValueEnumerator<TKey, TValue>>
            , public KShared<StoreKeyValueEnumerator<TKey, TValue>>
            , public IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>
        {
            K_FORCE_SHARED(StoreKeyValueEnumerator)
            K_SHARED_INTERFACE_IMP(IDisposable)
            K_SHARED_INTERFACE_IMP(IAsyncEnumerator)

        public:
            static ktl::StatusCode Create(
                /* [in] */ IStore<TKey, TValue> & store,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ IEnumerator<TKey> & keys,
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ ReadMode readMode,
                /* [in] */ KAllocator & allocator,
                /* [out] */ KSharedPtr<IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>> & result)
            {
                result = _new(COMPONENTKEYENUMERATOR_TAG, allocator) StoreKeyValueEnumerator(store, keyComparer, keys, storeTransaction, readMode);
                if (!result)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                return STATUS_SUCCESS;
            }

            KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> GetCurrent() override
            {
                if (isDone_)
                {
                    throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
                }

                return current_;
            }

            ktl::Awaitable<bool> MoveNextAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override
            {
                if (isDone_)
                {
                    co_return false;
                }
                
                while (keysEnumeratorSPtr_->MoveNext())
                {
                    TKey key = keysEnumeratorSPtr_->Current();
                    
                    // TODO:
                    // Since the output sequence should not have duplicate keys, we check for them here
                    // Ideally, there should be no duplicates in the input
                    if (isPreviousSet_ && keyComparerSPtr_->Compare(key, previousKey_) == 0)
                    {
                        continue;
                    }

                    KSharedPtr<Store<TKey, TValue>> storeSPtr = static_cast<Store<TKey, TValue> *>(storeSPtr_.RawPtr());

                    KeyValuePair<std::int64_t, TValue> kvpair;
                    bool exists = co_await storeSPtr->TryGetValueAsync(
                        *storeTransactionSPtr_, 
                        key, 
                        Common::TimeSpan::FromSeconds(Constants::EnumerationGetValueTimeoutSeconds), 
                        kvpair, 
                        readMode_,
                        ktl::CancellationToken::None);

                    if (exists)
                    {
                        current_ = KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>(key, kvpair);
                        co_return true;
                    }
                    
                  cancellationToken.ThrowIfCancellationRequested();
                }

                isDone_ = true;
                co_return false;
            }

            void Reset() override
            {
                // TODO: IEnumerator also needs a Reset() method
                throw ktl::Exception(STATUS_NOT_IMPLEMENTED);
            }

            void Dispose() override
            {
                Close();
            }

            void Close()
            {
                keysEnumeratorSPtr_ = nullptr;
                storeTransactionSPtr_ = nullptr;
                storeSPtr_ = nullptr;
            }

        private:
            StoreKeyValueEnumerator(
                /* [in] */ IStore<TKey, TValue> & store,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ IEnumerator<TKey> & keys,
                /* [in] */ IStoreTransaction<TKey, TValue> & storeTransaction,
                /* [in] */ ReadMode readMode) :
                keysEnumeratorSPtr_(&keys),
                storeTransactionSPtr_(&storeTransaction),
                storeSPtr_(&store),
                keyComparerSPtr_(&keyComparer),
                readMode_(readMode)
            {
            }

            KSharedPtr<IEnumerator<TKey>> keysEnumeratorSPtr_;
            KSharedPtr<IStoreTransaction<TKey, TValue>> storeTransactionSPtr_;
            KSharedPtr<IStore<TKey, TValue>> storeSPtr_;
            KSharedPtr<IComparer<TKey>> keyComparerSPtr_;
            ReadMode readMode_;

            bool isDone_ = false;
            KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> current_;
            
            bool isPreviousSet_ = false;
            TKey previousKey_;
        };

        template<typename TKey, typename TValue>
        StoreKeyValueEnumerator<TKey, TValue>::~StoreKeyValueEnumerator()
        {
        }
    }
}
