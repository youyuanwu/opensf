// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define PARTITIONCOMPARER_TAG 'rpCP'

namespace Data
{
    namespace TStore
    {
        template <typename TKey, typename TValue>
        class PartitionComparer 
        : public IComparer<IPartition<TKey, TValue>>
        , public KObject<PartitionComparer<TKey, TValue>>
        , public KShared<PartitionComparer<TKey, TValue>>
        {
            K_FORCE_SHARED(PartitionComparer)
            K_SHARED_INTERFACE_IMP(IComparer)

        public:
            static ktl::StatusCode Create(
                    /* [in] */ IComparer<TKey>& comparer,
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(PARTITIONCOMPARER_TAG, allocator) PartitionComparer(comparer);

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

            int Compare(/* [in] */ const IPartition<TKey, TValue>& x, /* [in] */ const IPartition<TKey, TValue>& y) const
            {
                const TKey& xKey = x.GetFirstKey();
                const TKey& yKey = y.GetFirstKey();
                return comparerSPtr_->Compare(xKey, yKey);
            }

        private:
            KSharedPtr<IComparer<TKey>> comparerSPtr_;
            PartitionComparer(/* [in] */ IComparer<TKey>& comparer);
        };

        template <typename TKey, typename TValue>
        PartitionComparer<TKey, TValue>::PartitionComparer(/* [in] */ IComparer<TKey>& comparer)
            : comparerSPtr_(&comparer)
        {
        }

        template <typename TKey, typename TValue>
        PartitionComparer<TKey, TValue>::~PartitionComparer()
        {
        }
    }
}


