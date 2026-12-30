// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define DELATAENUM_TAG 'meID'

namespace Data
{
   namespace TStore
   {
      template<typename TKey, typename TValue>

      //
      // Enumerates delta states from the delta list in the reverse order of index.
      //
      class DeltaEnumerator : public IEnumerator<KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>
      {
         K_FORCE_SHARED(DeltaEnumerator)

      public:
         static ktl::StatusCode Create(
            /* [in] */ ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>& deltaList,
            /* [in] */ std::uint32_t highestIndex,
            /* [in] */ KAllocator & allocator,
            /* [out] */ KSharedPtr<DeltaEnumerator> & result)
         {
            ktl::StatusCode status;
            SPtr output = _new(DELATAENUM_TAG, allocator) DeltaEnumerator(deltaList, highestIndex);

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

      public:

         KSharedPtr<DifferentialStoreComponent<TKey, TValue>> Current()
         {
            return currentComponent_;
         }

         bool MoveNext()
         {
            if (index_ <= 0)
            {
               return false;
            }

            componentSPtr_->TryGetValue(index_--, currentComponent_);
            ASSERT_IFNOT(currentComponent_ != nullptr, "current component cannot be null");
            return true;
         }

      private:
         NOFAIL DeltaEnumerator(/* [in] */ ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>& deltaList, /* [in] */ std::uint32_t highestIndex);

         KSharedPtr<ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>> componentSPtr_;
         KSharedPtr<DifferentialStoreComponent<TKey, TValue>> currentComponent_;
         std::uint32_t index_;

      };

      template <typename TKey, typename TValue>
      DeltaEnumerator<TKey, TValue>::DeltaEnumerator(/* [in] */ ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>& deltaList, /* [in] */ std::uint32_t highestIndex)
         : componentSPtr_(&deltaList),
         index_(highestIndex)
      {
      }

      template <typename TKey, typename TValue>
      DeltaEnumerator<TKey, TValue>::~DeltaEnumerator()
      {
      }
   }
}
