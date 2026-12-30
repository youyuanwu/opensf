// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <shared_mutex>

#include <algorithm>
#include <atomic>
#include <memory>

#define CONCURRENTHASHTABLE_TAG 'btHC'

namespace Data
{
    namespace Utilities
    {
        // Concurrent re-implementation of KHashTable, with inspiration from CLR ConcurrentDictionary implementation
        // Enumeration is NOT lock free and will prevent writes to buckets sharing the same lock that the enumeration is on
        // Active enumeration will also prevent resizes
        // Number of locks does not grow/shrink when table is resized

        template<typename TKey, typename TValue>
        class ConcurrentHashTable sealed : public IDictionary<TKey, TValue>
        {
            K_FORCE_SHARED(ConcurrentHashTable)

        private:
            class HashElement;
            using Buckets = std::unique_ptr<HashElement*[]>;
            class Enumerator;

            friend class Enumerator;

        public:
            typedef KDelegate<std::uint32_t(const TKey& Key)> HashFunctionType;
            typedef KDelegate<bool(/* [in] */ const TKey& KeyOne, /* [in] */ const TKey& KeyTwo)> EqualityComparisonFunctionType;

        public:
            __declspec(property(get = get_Count)) std::uint32_t Count;
            std::uint32_t get_Count() const override
            {
                return static_cast<std::uint32_t>(count_);
            }

            static ktl::StatusCode Create(
                /* [in] */ HashFunctionType hashFunction,
                /* [in] */ std::uint32_t concurrencyLevel,
                /* [in] */ KAllocator& allocator,
                /* [out] */ SPtr & result)
            {
                if (!concurrencyLevel) { return STATUS_INVALID_PARAMETER; }
                SPtr output = _new(CONCURRENTHASHTABLE_TAG, allocator) ConcurrentHashTable(hashFunction, concurrencyLevel);

                if (!output)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                if (!ktl::status::succeeded(output->Status())) { return output->Status(); }
                result = std::move(output);
                return STATUS_SUCCESS;
            }

            bool TryGetValue(
                /* [in] */ const TKey& key,
                /* [out] */ TValue & data) const override
            {
                while (true)
                {
                    auto buckets = numBuckets_.load();
                    std::uint32_t locus = hashFunction_(key) % buckets;

                    std::shared_mutex & lock = locks_[locus % numLocks_];
                    std::shared_lock guard(lock);

                    if (buckets != numBuckets_)
                    {
                        // Table was resized, we may be holding onto the wrong lock. Retry...
                        continue;
                    }

                    HashElement* node = table_[locus];
                    for (; node; node = node->Next)
                    {
                        if (AreEqual(node->Key, key))
                        {
                            data = node->Data;
                            return true;
                        }
                    }

                    return false;
                }
            }

            bool ContainsKey(/* [in] */ const TKey& key) const override
            {
                TValue value;
                bool exists = TryGetValue(key, value);
                return exists;
            }

            void Add(/* [in] */ const TKey& key, /* [in] */ const TValue& value) override
            {
                bool added = TryAdd(key, value);
                if (!added)
                {
                    throw ktl::Exception(STATUS_OBJECT_NAME_COLLISION);
                }
            }

            bool Remove(/* [in] */ const TKey& key) override
            {
                TValue value;
                return TryRemove(key, value);
            }

            void Clear() override
            {
                auto emptyTable = AllocateBuckets(Primes[0]);
                if (emptyTable == nullptr)
                {
                    throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
                }

                // Acquire all locks
                for (std::uint32_t i = 0; i < numLocks_; i++)
                {
                    locks_[i].lock();
                }

                auto oldNumBuckets = numBuckets_.load();

                currentPrimeIndex_ = 0;
                numBuckets_ = Primes[currentPrimeIndex_];
                table_.swap(emptyTable);
                count_ = 0;

                // Release all locks
                for (std::uint32_t i = 0; i < numLocks_; i++)
                {
                    locks_[i].unlock();
                }

                FreeNodes(emptyTable, oldNumBuckets);
            }

            // Using this enumerator is potentially dangerous since it is not lock free
            // As a worst case scenario, multiple enumerators could be created that collectively take all the locks.
            // If these enumerators are abandoned, no more writes can occur
            KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const override
            {
                KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> result;
                KSharedPtr<ConcurrentHashTable<TKey, TValue>> hashTable = const_cast<ConcurrentHashTable<TKey, TValue> *>(this);
                ktl::StatusCode status = Enumerator::Create(*hashTable, this->GetThisAllocator(), result);

                if (!ktl::status::succeeded(status))
                {
                    throw ktl::Exception(status);
                }

                return result;
            }

        public:
            bool TryAdd(/* [in] */ const TKey& key, /* [in] */ const TValue& value)
            {
                bool added;
                AddOrUpdateInternal(key, value, /* forceUpdate: */ false, added);
                return added;
            }

            void AddOrUpdate(/* [in] */ const TKey& key, /* [in] */ const TValue& value, /* [out] */ bool & added)
            {
                AddOrUpdateInternal(key, value, /* forceUpdate: */ true, added);
            }

            bool TryRemove(/* [in] */ const TKey& key, /* [out] */ TValue& value)
            {
                bool removed = false;
                bool resizeNeeded = false;

                while (true)
                {
                    auto buckets = numBuckets_.load();
                    std::uint32_t locus = hashFunction_(key) % buckets;
                    std::shared_mutex & lock = locks_[locus % numLocks_];

                    {
                        std::lock_guard guard(lock);

                        if (buckets != numBuckets_)
                        {
                            // Table was re-sized so it is possible that wrong lock is taken. Retry...
                            continue;
                        }

                        HashElement* node = table_[locus];
                        HashElement* previous = nullptr;

                        for (; node != nullptr; previous = node, node = node->Next)
                        {
                            if (AreEqual(node->Key, key))
                            {
                                if (previous)
                                {
                                    previous->Next = node->Next;
                                }
                                else
                                {
                                    table_[locus] = node->Next;
                                }

                                value = node->Data;

                                _delete(node);
                                std::int64_t newCount = --count_;
                                resizeNeeded = IsUnderSaturated(newCount);

                                removed = true;
                                break;
                            }
                        }
                    }

                    // This is done outside of lock so that resize does not deadlock

                    if (resizeNeeded)
                    {
                        Resize(buckets, false);
                    }

                    return removed;
                }
            }

        private:
            void AddOrUpdateInternal(
                /* [in] */ const TKey& key,
                /* [in] */ const TValue& value,
                /* [in] */ bool forceUpdate,
                /* [out] */ bool & keyAdded)
            {
                bool resizeNeeded = false;

                while (true)
                {
                    auto buckets = numBuckets_.load();
                    std::uint32_t hashValue = hashFunction_(key);
                    std::uint32_t locus = hashValue % buckets;

                    std::shared_mutex & lock = locks_[locus % numLocks_];

                    {
                        std::lock_guard guard(lock);

                        if (buckets != numBuckets_)
                        {
                            // Resize occurred and so it is possible wrong lock was held. Retry...
                            continue;
                        }

                        HashElement* node = table_[locus];
                        HashElement* previous = nullptr;

                        for (; node != nullptr; previous = node, node = node->Next)
                        {
                            if (AreEqual(node->Key, key))
                            {
                                if (forceUpdate)
                                { 
                                    node->Data = value;
                                }

                                keyAdded = false;
                                return;
                            }
                        }

                        // Didn't find pre-existing key, so add a new one
                        HashElement* newNode = _new(CONCURRENTHASHTABLE_TAG, this->GetThisAllocator()) HashElement(key, value, hashValue);

                        if (newNode == nullptr)
                        {
                            throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
                        }

                        if (previous)
                        {
                            previous->Next = newNode;
                        }
                        else
                        {
                            table_[locus] = newNode;
                        }

                        std::int64_t newCount = ++count_;
                        resizeNeeded = IsOverSaturated(newCount);
                    }
                    
                    // This is done outside the lock so that resize does not deadlock

                    if (resizeNeeded)
                    {
                        Resize(buckets, true);
                    }

                    keyAdded = true;
                    return;
                }
            }

            static Buckets AllocateBuckets(std::uint32_t count)
            {
                return Buckets(new (std::nothrow) HashElement*[count]{});
            }

            static void FreeNodes(Buckets const& buckets, std::uint32_t count)
            {
                if (!buckets) { return; }
                for (std::uint32_t i = 0; i < count; ++i)
                {
                    auto node = buckets[i];
                    while (node)
                    {
                        auto next = node->Next;
                        _delete(node);
                        node = next;
                    }
                }
            }

            // Resize should be called sparingly
            // Since Resize takes all the locks, there can potentially be a pause in the system while all threads wait for the resize to complete
            void Resize(/* [in] */ std::uint32_t bucketCount, /* [in] */ bool grow)
            {

                // First thread to get first lock gets to do the resizing
                std::lock_guard guard(locks_[0]);

                if (bucketCount != numBuckets_)
                {
                    // Some other thread resized, nothing needs to be done
                    return;
                }

                // Get rest of locks
                for (std::uint32_t i = 1; i < numLocks_; i++)
                {
                    locks_[i].lock();
                }

                KFinally([&] {
                    for (std::uint32_t i = 1; i < numLocks_; i++)
                    {
                        locks_[i].unlock();
                    }
                });

                if (table_ == nullptr)
                {
                    throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
                }

                auto nextIndex = currentPrimeIndex_ + (grow ? 1 : -1);
                if (nextIndex < 0 || nextIndex >= PrimesSize) { return; }
                std::uint32_t newSize = Primes[nextIndex];

                // Create the new hash bucket table
                auto tempTable = AllocateBuckets(newSize);

                if (tempTable == nullptr)
                {
                    throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
                }

                // TODO: Grow locks array?

                // Redistribute all elements to the new hash bucket table
                for (std::uint32_t bucket = 0; bucket < numBuckets_; bucket++)
                {
                    HashElement* nextNode = table_[bucket];
                    while (nextNode != nullptr)
                    {
                        HashElement* currentNode = nextNode;
                        nextNode = currentNode->Next;

                        std::uint32_t newLocus = currentNode->HashValue % newSize;
                        currentNode->Next = tempTable[newLocus];
                        tempTable[newLocus] = currentNode;
                    }
                }

                table_ = std::move(tempTable);
                currentPrimeIndex_ = nextIndex;
                numBuckets_ = newSize;
            }

            inline bool IsUnderSaturated(/* [in] */ std::int64_t count)
            {
                // The undersaturation percentage is really low because we only want to shrink the table when there is a great benefit
                // Since Resize takes all the locks, there can potentially be a pause in the system while all threads wait for the resize to complete

                std::int64_t saturationPercentage = (count * 100) / static_cast<std::int64_t>(numBuckets_);
                return saturationPercentage < 10; 
            }

            inline bool IsOverSaturated(/* [in] */ std::int64_t count)
            {
                std::int64_t saturationPercentage = (count * 100) / static_cast<std::int64_t>(numBuckets_);
                return saturationPercentage > 60;
            }

            inline bool AreEqual(/* [in] */ TKey const & keyOne, /* [in] */ TKey const & keyTwo) const
            {
                if (!equalityFunctionSet_)
                {
                    return keyOne == keyTwo;
                }

                return equalityFunction_(keyOne, keyTwo);
            }

            ConcurrentHashTable(
                /* [in] */ HashFunctionType hashFunction,
                /* [in] */ std::uint32_t concurrencyLevel)
                : hashFunction_(hashFunction)
                , numLocks_(concurrencyLevel)
                , currentPrimeIndex_(0)
            {
                numBuckets_ = Primes[currentPrimeIndex_];
                table_ = AllocateBuckets(numBuckets_);
                if (table_ == nullptr)
                {
                    this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
                    return;
                }

                locks_.reset(new (std::nothrow) std::shared_mutex[numLocks_]);
                if (locks_ == nullptr)
                {
                    this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
                    return;
                }
            }

        private:
            class HashElement
            {
            public:
                const TKey    Key;
                TValue        Data;
                HashElement*  Next = nullptr;
                const std::uint32_t   HashValue;

                HashElement(const TKey&  key, const TValue& value, std::uint32_t hashValue) :
                    Key(key),
                    Data(value),
                    HashValue(hashValue)
                {
                }
            };

        private:
            Buckets table_;
            // Readers select a stripe before locking, then recheck its modulus under the lock.
            std::atomic<std::uint32_t> numBuckets_;

            HashFunctionType hashFunction_;

            std::unique_ptr<std::shared_mutex[]> locks_;
            std::uint32_t numLocks_;

            EqualityComparisonFunctionType equalityFunction_;
            bool equalityFunctionSet_ = false;

            std::atomic<std::int64_t> count_ = 0;

            std::int32_t currentPrimeIndex_;
            static std::uint32_t const      Primes[];
            static const std::int32_t      PrimesSize;
        };

        template<typename TKey, typename TValue>
        ConcurrentHashTable<TKey, TValue>::~ConcurrentHashTable()
        {
            FreeNodes(table_, numBuckets_);
        }

        template <typename TKey, typename TValue>
        std::uint32_t const ConcurrentHashTable<TKey, TValue>::Primes[] =
        {
            1,          3,          7,          17,         37,         79,         163,        331,        673,        
            1361,       2729,       5471,       10949,      21911,      43853,      87719,      175447,     350899,     
            701819,     1403641,    2807303,    5614657,    11229331,   22458671,   44917381,   89834777,   179669557,  
            359339171,  718678369,  1437356741, 2874713497
        };

        template <typename TKey, typename TValue>
        const std::int32_t ConcurrentHashTable<TKey, TValue>::PrimesSize = sizeof(Primes) / sizeof(std::uint32_t);
    }
}
