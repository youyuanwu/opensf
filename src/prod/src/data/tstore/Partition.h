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
                /* [in] */ int maxsize,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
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
                /* [in] */ int maxSize,
                /* [in] */ int initialSize,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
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

            void Add(/* [in] */ const TKey& key, /* [in] */ const TValue& value)
            {
                return keyValueListSPtr_->Add(key, value);
            }

            const TKey& GetKey(/* [in] */ int index) const
            {
                return keyValueListSPtr_->GetKey(index);
            }

            const TValue& GetValue(/* [in] */ int index) const
            {
                return keyValueListSPtr_->GetValue(index);
            }

            void UpdateValue(/* [in] */ int index, /* [in] */ const TValue& value)
            {
                return keyValueListSPtr_->UpdateValue(index, value);
            }

            int BinarySearch(/* [in] */ const TKey& key, /* [in] */ const IComparer<TKey>& comparer)
            {
                return keyValueListSPtr_->BinarySearch(key, comparer);
            }

        private:
            Partition(/* [in] */ int maxSize);
            Partition(/* [in] */ int initialSize, /* [in] */ int maxSize);
            KSharedPtr<KeyValueList<TKey, TValue>> keyValueListSPtr_;
        };

        template <typename TKey, typename TValue>
        Partition<TKey, TValue>::Partition(/* [in] */ int maxSize)
        {
           ktl::StatusCode status = KeyValueList<TKey, TValue>::Create(maxSize, this->GetThisAllocator(), keyValueListSPtr_);
           this->SetConstructorStatus(status);
        }

        template <typename TKey, typename TValue>
        Partition<TKey, TValue>::Partition(/* [in] */ int initialSize, /* [in] */ int maxSize)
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
