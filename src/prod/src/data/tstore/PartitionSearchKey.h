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

            void Add(const TKey&, const TValue&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            const TKey& GetKey(int) const
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            const TValue& GetValue(int) const
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            void UpdateValue(int, const TValue&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            int BinarySearch(const TKey&, const IComparer<TKey>&)
            {
                throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //TODO: Pick the right status for NotImplementedException
            }

            PartitionSearchKey<TKey, TValue>(TKey key);
            ~PartitionSearchKey<TKey, TValue>();

        private:
            TKey creationValue_;
        };

        template<typename TKey, typename TValue>
        PartitionSearchKey<TKey, TValue>::PartitionSearchKey(TKey key):
            creationValue_(key)
        {
        }

        template<typename TKey, typename TValue>
        PartitionSearchKey<TKey, TValue>::~PartitionSearchKey()
        {
        }
    }
}

