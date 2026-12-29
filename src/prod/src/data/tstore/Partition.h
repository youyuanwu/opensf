// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define PARTITION_TAG 'ntRP'

namespace Data
{
    namespace TStore
    {
        template<typename TKey, typename TValue>
        class Partition : public KObject<Partition<TKey, TValue>>, public KShared<Partition<TKey, TValue>>, public IPartition<TKey, TValue>
        {
            K_FORCE_SHARED(Partition)

        public:
            static ktl::StatusCode Create(
                int maxsize,
                KAllocator & allocator,
                SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(PARTITION_TAG, allocator) Partition(maxsize);

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

            static ktl::StatusCode Create(
                int maxSize,
                int initialSize,
                KAllocator & allocator,
                SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(PARTITION_TAG, allocator) Partition(maxSize, initialSize);

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

            const TKey& GetFirstKey() const
            {
                return GetKey(0);
            }

            int Count()
            {
                return keyValueListSPtr_->Count();
            }

            void Add(const TKey& key, const TValue& value)
            {
                return keyValueListSPtr_->Add(key, value);
            }

            const TKey& GetKey(int index) const
            {
                return keyValueListSPtr_->GetKey(index);
            }

            const TValue& GetValue(int index) const
            {
                return keyValueListSPtr_->GetValue(index);
            }

            void UpdateValue(int index, const TValue& value)
            {
                return keyValueListSPtr_->UpdateValue(index, value);
            }

            int BinarySearch(const TKey& key, const IComparer<TKey>& comparer)
            {
                return keyValueListSPtr_->BinarySearch(key, comparer);
            }

        private:
            Partition(int maxSize);
            Partition(int initialSize, int maxSize);
            KSharedPtr<KeyValueList<TKey, TValue>> keyValueListSPtr_;
        };

        template <typename TKey, typename TValue>
        Partition<TKey, TValue>::Partition(int maxSize)
        {
           ktl::StatusCode status = KeyValueList<TKey, TValue>::Create(maxSize, this->GetThisAllocator(), keyValueListSPtr_);
           this->SetConstructorStatus(status);
        }

        template <typename TKey, typename TValue>
        Partition<TKey, TValue>::Partition(int initialSize, int maxSize)
        {
           ktl::StatusCode status = KeyValueList<TKey, TValue>::Create(initialSize, maxSize, this->GetThisAllocator(), keyValueListSPtr_);
           this->SetConstructorStatus(status);
        }

        template <typename TKey, typename TValue>
        Partition<TKey, TValue>::~Partition()
        {
        }
    }
}
