// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

#define AGGREGATEDSTATE_TAG 'tsGA'

namespace Data
{
   namespace TStore
   {
      template <typename TKey, typename TValue>
      class AggregatedStoreComponent : public KObject<AggregatedStoreComponent<TKey, TValue>>, public KShared<AggregatedStoreComponent<TKey, TValue>>
      {
         K_FORCE_SHARED(AggregatedStoreComponent)

      public:
         typedef KDelegate<std::uint32_t(const TKey & Key)> HashFunctionType;

         static ktl::StatusCode Create(
            /* [in] */ IComparer<TKey>& keyComparer,
            /* [in] */ StoreTraceComponent& traceComponent,
            /* [in] */ KAllocator& allocator,
            /* [out] */ SPtr& result)
         {
            ktl::StatusCode status;
            SPtr output = _new(AGGREGATEDSTATE_TAG, allocator) AggregatedStoreComponent(keyComparer, traceComponent);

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
            /* [in] */ ConsolidatedStoreComponent<TKey, TValue>& consolidatedStoreComponent,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ StoreTraceComponent& traceComponent,
            /* [in] */ KAllocator& allocator,
            /* [out] */ SPtr& result)
         {
            ktl::StatusCode status;
            SPtr output = _new(AGGREGATEDSTATE_TAG, allocator) AggregatedStoreComponent(consolidatedStoreComponent, keyComparer, traceComponent);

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

         __declspec(property(get = get_Index)) std::uint32_t Index;
         std::uint32_t get_Index() const
         {
            return index_;
         }

         __declspec(property(get = get_DeltaDifferentialStateList)) KSharedPtr<ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>> DeltaDifferentialStateList;
         KSharedPtr<ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>> get_DeltaDifferentialStateList() const
         {
            return deltaDifferentialStateListSPtr_;
         }

         KSharedPtr<ConsolidatedStoreComponent<TKey, TValue>> GetConsolidatedState() const
         {
            return consolidatedStoreComponentSPtr_;
         }

         KSharedPtr<VersionedItem<TValue>> Read(/* [in] */ TKey& key) const
         {
            KSharedPtr<VersionedItem<TValue>> versionedItemSPtr = nullptr;

            KSharedPtr<DeltaEnumerator<TKey, TValue>> deltaEnumerator = nullptr;
            ktl::StatusCode status = DeltaEnumerator<TKey, TValue>::Create(*DeltaDifferentialStateList, index_, this->GetThisAllocator(), deltaEnumerator);
            Diagnostics::Validate(status);

            while (deltaEnumerator->MoveNext())
            {
               auto deltaState = deltaEnumerator->Current();
               ASSERT_IFNOT(deltaState != nullptr, "deltaState != nullptr");

               versionedItemSPtr = deltaState->Read(key);

               if (versionedItemSPtr != nullptr)
               {
                  return versionedItemSPtr;
               }
            }

            versionedItemSPtr = consolidatedStoreComponentSPtr_->Read(key);
            return versionedItemSPtr;
         }

         KSharedPtr<VersionedItem<TValue>> Read(/* [in] */ TKey& key, /* [in] */ std::int64_t visbilityLsn) const
         {
            KSharedPtr<VersionedItem<TValue>> versionedItemSPtr = nullptr;

            KSharedPtr<DeltaEnumerator<TKey, TValue>> deltaEnumerator = nullptr;
            ktl::StatusCode status = DeltaEnumerator<TKey, TValue>::Create(*DeltaDifferentialStateList, index_, this->GetThisAllocator(), deltaEnumerator);
            Diagnostics::Validate(status);

            while (deltaEnumerator->MoveNext())
            {
               auto deltaState = deltaEnumerator->Current();
               ASSERT_IFNOT(deltaState != nullptr, "deltaState != nullptr");

               versionedItemSPtr = deltaState->Read(key, visbilityLsn);

               if (versionedItemSPtr != nullptr)
               {
                  return versionedItemSPtr;
               }
            }

            versionedItemSPtr = consolidatedStoreComponentSPtr_->Read(key, visbilityLsn);

            return versionedItemSPtr;
         }

         bool ContainsKey(/* [in] */ TKey& key) const
         {
            KSharedPtr<DeltaEnumerator<TKey, TValue>> deltaEnumerator = nullptr;
            ktl::StatusCode status = DeltaEnumerator<TKey, TValue>::Create(*DeltaDifferentialStateList, index_, this->GetThisAllocator(), deltaEnumerator);
            Diagnostics::Validate(status);

            while (deltaEnumerator->MoveNext())
            {
               auto deltaState = deltaEnumerator->Current();
               ASSERT_IFNOT(deltaState != nullptr, "deltaState != nullptr");

               if (deltaState->ContainsKey(key))
               {
                  return true;
               }
            }

            return consolidatedStoreComponentSPtr_->ContainsKey(key);
         }

         std::int64_t Count() const
         {
            std::int64_t count = 0;
            auto deltaDifferentialStateListEnumerator = deltaDifferentialStateListSPtr_->GetEnumerator();

            while (deltaDifferentialStateListEnumerator->MoveNext())
            {
               auto currentItem = deltaDifferentialStateListEnumerator->Current();
               auto currentComponent = currentItem.Value;
               count = count + currentComponent->Count();
            }

            return count + consolidatedStoreComponentSPtr_->Count();
         }

         std::int64_t GetMemorySize(/* [in] */ std::int64_t estimatedKeySize) const
         {
            std::int64_t size = 0;
            auto deltaDifferentialStateListEnumerator = deltaDifferentialStateListSPtr_->GetEnumerator();

            while (deltaDifferentialStateListEnumerator->MoveNext())
            {
                auto currentItem = deltaDifferentialStateListEnumerator->Current();
                auto componentSPtr = currentItem.Value;
                size += componentSPtr->Size;
                size += (estimatedKeySize + Constants::ValueMetadataSizeBytes) * componentSPtr->Count();
            }

            return size + consolidatedStoreComponentSPtr_->Size + (estimatedKeySize + Constants::ValueMetadataSizeBytes) * consolidatedStoreComponentSPtr_->Count();
         }

         void AddToMemorySize(/* [in] */ std::int64_t size)
         {
            // Preethas : These elements could be present in one of the delta states but the size of consolidated state is incremented
            // It is okay to be approximate here.
            consolidatedStoreComponentSPtr_->AddToMemorySize(size);
         }

         void AppendDeltaDifferentialState(/* [in] */ DifferentialStoreComponent<TKey, TValue>& deltaState)
         {
            // Avoid incrementing index before insertion.
            std::uint32_t localIndex = index_;
            auto deltaStateSPtr = &deltaState;
            bool add = deltaDifferentialStateListSPtr_->TryAdd(++localIndex, deltaStateSPtr);
            ASSERT_IFNOT(add, "Failed to add index {0} to differential list", localIndex);
            index_ = localIndex;
         }

         KSharedPtr<IEnumerator<TKey>> GetSortedKeyEnumerable(/* [in] */ bool useFirstKey, /* [in] */ TKey & firstKey, /* [in] */ bool useLastKey, /* [in] */ TKey & lastKey)
         {
             std::vector<KSharedPtr<IEnumerator<TKey>>> enumerators;
             
             auto deltaDifferentialStateListEnumerator = deltaDifferentialStateListSPtr_->GetEnumerator();

             while (deltaDifferentialStateListEnumerator->MoveNext())
             {
                 auto currentItem = deltaDifferentialStateListEnumerator->Current();
                 auto componentSPtr = currentItem.Value;
                 auto filterableEnumerator = componentSPtr->GetEnumerableNewKeys();

                 if (useFirstKey)
                 {
                     filterableEnumerator->MoveTo(firstKey);
                 }

                 KSharedPtr<IEnumerator<TKey>> enumerator = static_cast<IEnumerator<TKey> *>(filterableEnumerator.RawPtr());
                 enumerators.push_back(std::move(enumerator));
             }

             auto consolidatedEnumerator = consolidatedStoreComponentSPtr_->EnumerateKeys();
             if (useFirstKey)
             {
                 consolidatedEnumerator->MoveTo(firstKey);
             }
             
             KSharedPtr<IEnumerator<TKey>> enumerator = static_cast<IEnumerator<TKey> *>(consolidatedEnumerator.RawPtr());

             enumerators.push_back(std::move(enumerator));

             KSharedPtr<IEnumerator<TKey>> resultSPtr;
             ktl::StatusCode status = SortedSequenceMergeEnumerator<TKey>::Create(enumerators, *keyComparerSPtr_, useFirstKey, firstKey, useLastKey, lastKey, this->GetThisAllocator(), resultSPtr);
             Diagnostics::Validate(status);
             ASSERT_IFNOT(resultSPtr != nullptr, "result enumerator should not be null");
             return resultSPtr;
         }

         KSharedPtr<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> GetKeysAndValuesEnumerator()
         {
             using Entry = KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>;
             std::vector<KSharedPtr<IEnumerator<Entry>>> enumerators;

             auto deltaDifferentialStateListEnumerator = deltaDifferentialStateListSPtr_->GetEnumerator();

             while (deltaDifferentialStateListEnumerator->MoveNext())
             {
                 auto currentItem = deltaDifferentialStateListEnumerator->Current();
                 auto componentSPtr = currentItem.Value;

                 auto differentialEnumerator = componentSPtr->GetKeyAndValues();

                 KSharedPtr<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> enumerator = static_cast<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>> *>(differentialEnumerator.RawPtr());
                 enumerators.push_back(std::move(enumerator));
             }

             auto consolidatedStateEnumerator = consolidatedStoreComponentSPtr_->EnumerateEntries();
             KSharedPtr<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> enumerator = static_cast<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>> *>(consolidatedStateEnumerator.RawPtr());
             enumerators.push_back(std::move(enumerator));

             KSharedPtr<KeyVersionedItemComparer<TKey, TValue>> comparerSPtr;
             KeyVersionedItemComparer<TKey, TValue>::Create(*keyComparerSPtr_, this->GetThisAllocator(), comparerSPtr);

             KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>> defaultKV;
             KSharedPtr<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> resultSPtr;
             ktl::StatusCode status = SortedSequenceMergeEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>::Create(
                 enumerators,
                 *comparerSPtr, 
                 false, 
                 defaultKV, 
                 false, 
                 defaultKV, 
                 this->GetThisAllocator(), 
                 resultSPtr);
             Diagnostics::Validate(status);
             ASSERT_IFNOT(resultSPtr != nullptr, "result enumerator should not be null");
             return resultSPtr;
         }

         //KSharedPtr<IEnumerator<KSharedPtr<VersionedItem<TValue>>>> GetValuesForSweep()
         //{
         //   ULONG32 i = 0;
         //   for()

         //}

      private:
         AggregatedStoreComponent(/* [in] */ IComparer<TKey>& keyComparer, /* [in] */ StoreTraceComponent& traceComponent);
         AggregatedStoreComponent(
             /* [in] */ ConsolidatedStoreComponent<TKey, TValue>& consolidatedStoreComponent,
             /* [in] */ IComparer<TKey> & keyComparer,
             /* [in] */ StoreTraceComponent & traceComponent);

         KSharedPtr<ConsolidatedStoreComponent<TKey, TValue>> consolidatedStoreComponentSPtr_;
         KSharedPtr<ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>> deltaDifferentialStateListSPtr_;
         KSharedPtr<IComparer<TKey>> keyComparerSPtr_;

         StoreTraceComponent::SPtr traceComponent_;

         // Index starts with 1, zero is not a valid index.
         std::uint32_t index_ = 0;
      };

      template <typename TKey, typename TValue>
      AggregatedStoreComponent<TKey, TValue>::AggregatedStoreComponent(
         /* [in] */ IComparer<TKey>& keyComparer,
          /* [in] */ StoreTraceComponent & traceComponent):
          consolidatedStoreComponentSPtr_(nullptr),
          keyComparerSPtr_(&keyComparer),
          traceComponent_(&traceComponent)
      {
         ktl::StatusCode status = ConsolidatedStoreComponent<TKey, TValue>::Create(keyComparer, this->GetThisAllocator(), consolidatedStoreComponentSPtr_);
         if (!ktl::status::succeeded(status))
         {
            this->SetConstructorStatus(status);
            return;
         }

         status = ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>::Create(this->GetThisAllocator(), deltaDifferentialStateListSPtr_);
         this->SetConstructorStatus(status);
      }

      template <typename TKey, typename TValue>
      AggregatedStoreComponent<TKey, TValue>::AggregatedStoreComponent(
          /* [in] */ ConsolidatedStoreComponent<TKey, TValue>& consolidatedStoreComponent,
          /* [in] */ IComparer<TKey> & keyComparer,
          /* [in] */ StoreTraceComponent & traceComponent):
          consolidatedStoreComponentSPtr_(&consolidatedStoreComponent),
          keyComparerSPtr_(&keyComparer),
          traceComponent_(&traceComponent)
      {
         ktl::StatusCode status = ConcurrentDictionary<std::int64_t, KSharedPtr<DifferentialStoreComponent<TKey, TValue>>>::Create(this->GetThisAllocator(), deltaDifferentialStateListSPtr_);
         this->SetConstructorStatus(status);
      }

      template <typename TKey, typename TValue>
      AggregatedStoreComponent<TKey, TValue>::~AggregatedStoreComponent()
      {
      }
   }
}
