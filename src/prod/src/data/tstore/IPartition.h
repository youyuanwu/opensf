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
            virtual void Add(/* [in] */ const TKey& key, /* [in] */ const TValue& value) = 0;
            virtual const TKey& GetKey(/* [in] */ int index) const = 0;
            virtual const TValue& GetValue(/* [in] */ int index) const = 0;
            virtual void UpdateValue(/* [in] */ int index, /* [in] */ const TValue& value) = 0;
            virtual int BinarySearch(/* [in] */ const TKey& key, /* [in] */ const IComparer<TKey>& comparer) = 0;
        };
    }
}
