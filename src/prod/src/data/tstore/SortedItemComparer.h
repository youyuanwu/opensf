// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define ITEM_COMPARER_TAG 'moCI'

namespace Data
{
   namespace TStore
   {
      template<typename TKey, typename TValue>
      class SortedItemComparer 
       : public IComparer<KeyValuePair<TKey, TValue>>
       , public KObject<SortedItemComparer<TKey, TValue>>
       , public KShared<SortedItemComparer<TKey, TValue>>
      {
         K_FORCE_SHARED(SortedItemComparer)
         K_SHARED_INTERFACE_IMP(IComparer)

      public:
         static ktl::StatusCode Create(
            /* [in] */ IComparer<TKey>& keyComparer,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            result = _new(ITEM_COMPARER_TAG, allocator) SortedItemComparer(keyComparer);

            if (!result)
            {
               return STATUS_INSUFFICIENT_RESOURCES;
            }

            if (!ktl::status::succeeded(result->Status()))
            {
                return (SPtr(std::move(result)))->Status();
            }

            return STATUS_SUCCESS;
         }

         int Compare(
            /* [in] */ const KeyValuePair<TKey, TValue>& x,
            /* [in] */ const KeyValuePair<TKey, TValue>& y) const override
         {
            return keyComparerSPtr_->Compare(x.Key, y.Key);
         }

      private:
         SortedItemComparer(/* [in] */ IComparer<TKey>& keyComparer);

         KSharedPtr<IComparer<TKey>> keyComparerSPtr_;
      };

      template<typename TKey, typename TValue>
      SortedItemComparer<TKey, TValue>::SortedItemComparer(
         /* [in] */ IComparer<TKey>& keyComparer) :
         keyComparerSPtr_(&keyComparer)
      {
      }

      template <typename TKey, typename TValue>
      SortedItemComparer<TKey, TValue>::~SortedItemComparer()
      {
      }
   }
}
