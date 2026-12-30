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
        class PartitionSearchKey : public IPartition<TKey, TValue>
        {
        public:
            const TKey& GetFirstKey() const
            {
                return creationValue_;
            }

            int Count()
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            void Add(/* [in] */ const TKey&, /* [in] */ const TValue&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            const TKey& GetKey(/* [in] */ int) const
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            const TValue& GetValue(/* [in] */ int) const
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            void UpdateValue(/* [in] */ int, /* [in] */ const TValue&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            int BinarySearch(/* [in] */ const TKey&, /* [in] */ const IComparer<TKey>&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            PartitionSearchKey<TKey, TValue>(/* [in] */ TKey key);
            ~PartitionSearchKey<TKey, TValue>();

        private:
            TKey creationValue_;
        };

        template<typename TKey, typename TValue>
        PartitionSearchKey<TKey, TValue>::PartitionSearchKey(/* [in] */ TKey key):
            creationValue_(key)
        {
        }

        template<typename TKey, typename TValue>
        PartitionSearchKey<TKey, TValue>::~PartitionSearchKey()
        {
        }
    }
}

