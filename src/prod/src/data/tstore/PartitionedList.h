// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>

#define PARTITIONEDLIST_TAG 'tsLP'

namespace Data
{
    namespace TStore
    {
        template <typename TKey, typename TValue>
        class PartitionedList : public KObject<PartitionedList<TKey, TValue>>, public KShared<PartitionedList<TKey, TValue>>
        {
            K_FORCE_SHARED_WITH_INHERITANCE(PartitionedList)

        public:
            static ktl::StatusCode Create(
                /* [in] */ int maxSize,
                /* [in] */ KAllocator& allocator,
                /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(PARTITIONEDLIST_TAG, allocator) PartitionedList(maxSize);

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
                /* [in] */ int initialSize,
                /* [in] */ int maxSize,
                /* [in] */ KAllocator& allocator,
                /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(PARTITIONEDLIST_TAG, allocator) PartitionedList(initialSize, maxSize);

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

            int Count() const
            {
                return count_.load();
            }

            virtual void Add(/* [in] */ TKey key, /* [in] */ TValue value)
            {
                GrowIfNecessary();

                currentPartitionSPtr_->Add(key, value);
                ++count_;
            }

            TKey GetLastKey() const
            {
                int currentPartitionCount = currentPartitionSPtr_->Count();
                if (currentPartitionCount == 0)
                {
                    throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation); //Empty Partition List;
                }

                return currentPartitionSPtr_->GetKey(currentPartitionCount - 1);
            }

            KSharedPtr<PartitionedListEnumerator<TKey, TValue>> GetKeys()
            {
                KSharedPtr<PartitionedListEnumerator<TKey, TValue>> partitionedListEnumerator;
                ktl::StatusCode status = PartitionedListEnumerator<TKey, TValue>::Create(*partitionListSPtr_, this->GetThisAllocator(), partitionedListEnumerator);
                Diagnostics::Validate(status);
                return partitionedListEnumerator;
            }

            KSharedPtr<IEnumerator<TKey>> EnumerateKeys()
            {
                KSharedPtr<IEnumerator<TKey>> keyEnumeratorSPtr;
                PartitionedListKeysEnumerator<TKey, TValue>::Create(*GetKeys(), this->GetThisAllocator(), keyEnumeratorSPtr);
                return keyEnumeratorSPtr;
            }

        protected: 
            KSharedPtr<KSharedArray<KSharedPtr<Partition<TKey, TValue>>>> partitionListSPtr_;
            int maxSubListSize_;
            PartitionedList(/* [in] */ int maxSubListSize);

        private:
            void GrowIfNecessary()
            {
                if (currentPartitionSPtr_== nullptr || currentPartitionSPtr_->Count() == maxSubListSize_)
                {
                    AddNewPartition();
                }
            }
            
            void AddNewPartition(/* [in][optional] */ bool isFirstPartition = false)
            {
                if (partitionListSPtr_->Count() == static_cast<std::uint32_t>(MaxNumberOfSubLists_))
                {
                    throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
                }

                KSharedPtr<Partition<TKey, TValue>> newPartitionSPtr = nullptr;
                if (isFirstPartition)
                {
                    ktl::StatusCode status = Partition<TKey, TValue>::Create(maxSubListSize_, this->GetThisAllocator(), newPartitionSPtr);
                    Diagnostics::Validate(status);
                }
                else
                {
                    ktl::StatusCode status = Partition<TKey, TValue>::Create(maxSubListSize_, maxSubListSize_, this->GetThisAllocator(), newPartitionSPtr);
                    Diagnostics::Validate(status);
                }

                partitionListSPtr_->Append(newPartitionSPtr);
                currentPartitionSPtr_ = newPartitionSPtr;
            }

            std::atomic<std::int32_t> count_;
            const int MaxNumberOfSubLists_ = INT32_MAX;
            KSharedPtr<Partition<TKey, TValue>> currentPartitionSPtr_;
        };

        template <typename TKey, typename TValue>
        PartitionedList<TKey, TValue>::PartitionedList(/* [in] */ int maxSubListSize) :
           count_(0),
           maxSubListSize_(maxSubListSize)
        {
           ktl::StatusCode status;
           partitionListSPtr_ = _new(PARTITIONEDLIST_TAG, this->GetThisAllocator())KSharedArray<KSharedPtr<Partition<TKey, TValue>>>();

           if (!partitionListSPtr_)
           {
              this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
              return;
           }
           status = partitionListSPtr_->Status();
           this->SetConstructorStatus(status);
        }

        template <typename TKey, typename TValue>
        PartitionedList<TKey, TValue>::~PartitionedList()
        {
        }
    }
}
