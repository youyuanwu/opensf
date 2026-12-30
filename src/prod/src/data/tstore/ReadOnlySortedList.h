// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define READONLYSORTEDLIST_TAG 'roSL'

namespace Data
{
    namespace TStore
    {
        template<typename TKey, typename TValue>
        class ReadOnlySortedList sealed : public IDictionary<TKey, TValue>
        {
            K_FORCE_SHARED(ReadOnlySortedList)
        public:
            class Enumerator;
            class KeysEnumerator;

            static ktl::StatusCode Create(
                /* [in] */ IDictionary<TKey, TValue> & items,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ bool isAscending,
                /* [in] */ bool isInputSorted,
                /* [in] */ KAllocator& allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(READONLYSORTEDLIST_TAG, allocator) ReadOnlySortedList(items, keyComparer, isAscending, isInputSorted);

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

            __declspec(property(get = get_Count)) std::uint32_t Count;
            std::uint32_t get_Count() const override
            {
                return arraySPtr_->Count();
            }

            bool ContainsKey(/* [in] */ const TKey& key) const override
            {
                TValue value;
                KeyValuePair<TKey, TValue> searchItem(key, value);
                
                KSharedPtr<KSharedArray<Data::KeyValuePair<TKey, TValue>>> itemsSPtr = *(&arraySPtr_);
                
                auto index = Sorter<KeyValuePair<TKey, TValue>>::BinarySearch(searchItem, isAscending_, *keyValueComparerSPtr_, itemsSPtr);
                return index >= 0;
            }

            bool TryGetValue(/* [in] */ const TKey& key, /* [out] */ TValue& value) const override
            {
                KeyValuePair<TKey, TValue> searchItem(key, value);
                KSharedPtr<KSharedArray<Data::KeyValuePair<TKey, TValue>>> itemsSPtr = *(&arraySPtr_);
                
                auto index = Sorter<KeyValuePair<TKey, TValue>>::BinarySearch(searchItem, isAscending_, *keyValueComparerSPtr_, itemsSPtr);
                
                if (index < 0)
                {
                    return false;
                }

                KeyValuePair<TKey, TValue> result = (*arraySPtr_)[index];
                value = result.Value;
                return true;
            }

            KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const override
            {
                ktl::StatusCode status;
                KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> enumeratorSPtr;
                auto readOnlySortedList = const_cast<ReadOnlySortedList<TKey, TValue> *>(this);
                status = ReadOnlySortedList<TKey, TValue>::Enumerator::Create(*readOnlySortedList, enumeratorSPtr);
                if (!ktl::status::succeeded(status))
                {
                    return nullptr;
                }

                return enumeratorSPtr;
            }

            KSharedPtr<IFilterableEnumerator<TKey>> GetKeys() 
            {
                ktl::StatusCode status;
                KSharedPtr<IFilterableEnumerator<TKey>> enumeratorSPtr;
                auto readOnlySortedList = const_cast<ReadOnlySortedList<TKey, TValue> *>(this);
                status = ReadOnlySortedList<TKey, TValue>::KeysEnumerator::Create(*readOnlySortedList, enumeratorSPtr);
                if (!ktl::status::succeeded(status))
                {
                    return nullptr;
                }

                return enumeratorSPtr;
            }

            void Add(/* [in] */ const TKey & key, /* [in] */ const TValue & value) override
            {
                static_cast<void>(key);
                static_cast<void>(value);
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            bool Remove(/* [in] */ const TKey& key) override
            {
                static_cast<void>(key);
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            void Clear()
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }


        private:
            ReadOnlySortedList(/* [in] */ IDictionary<TKey, TValue> & items, /* [in] */ IComparer<TKey> & keyComparer, /* [in] */ bool isAscending, /* [in] */ bool isInputSorted);

            KSharedPtr<KSharedArray<KeyValuePair<TKey, TValue>>> arraySPtr_;
            bool isAscending_;
            KSharedPtr<SortedItemComparer<TKey, TValue>> keyValueComparerSPtr_;
        };

        template<typename TKey, typename TValue>
        ReadOnlySortedList<TKey, TValue>::ReadOnlySortedList(
            /* [in] */ IDictionary<TKey, TValue> & items,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ bool isAscending,
            /* [in] */ bool isInputSorted) :
            isAscending_(isAscending),
            arraySPtr_(nullptr),
            keyValueComparerSPtr_(nullptr)
        {
            static_cast<void>(keyComparer);
            arraySPtr_ = _new(READONLYSORTEDLIST_TAG, this->GetThisAllocator()) KSharedArray<Data::KeyValuePair<TKey, TValue>>();

            KSharedPtr<Data::IEnumerator<Data::KeyValuePair<TKey, TValue>>> enumeratorSPtr = items.GetEnumerator();
            while (enumeratorSPtr->MoveNext())
            {
                Data::KeyValuePair<TKey, TValue> current = enumeratorSPtr->Current();
                arraySPtr_->Append(current);
            }

            ktl::StatusCode status = SortedItemComparer<TKey, TValue>::Create(keyComparer, this->GetThisAllocator(), keyValueComparerSPtr_);
            Diagnostics::Validate(status);

            if (!isInputSorted)
            {
                Sorter<Data::KeyValuePair<TKey, TValue>>::QuickSort(isAscending, *keyValueComparerSPtr_, arraySPtr_);
            }
        }
        
        template<typename TKey, typename TValue>
        ReadOnlySortedList<TKey, TValue>::~ReadOnlySortedList()
        {
        }
    }
}
