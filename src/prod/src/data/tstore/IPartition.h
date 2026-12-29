// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        template <typename TKey, typename TValue>
        class IPartition
        {
        public:
            virtual const TKey& GetFirstKey() const = 0;
            virtual int Count() = 0;
            virtual void Add(const TKey& key, const TValue& value) = 0;
            virtual const TKey& GetKey(int index) const = 0;
            virtual const TValue& GetValue(int index) const = 0;
            virtual void UpdateValue(int index, const TValue& value) = 0;
            virtual int BinarySearch(const TKey& key, const IComparer<TKey>& comparer) = 0;
        };
    }
}
