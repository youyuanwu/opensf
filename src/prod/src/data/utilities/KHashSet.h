// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <unordered_set>

#define HASHSET_TAG 'teSH'

namespace Data
{
    namespace Utilities
    {
        // This is a mock hash set.
        template<typename T>
        class KHashSet sealed : 
            public KObject<KHashSet<T>>, 
            public KShared<KHashSet<T>>
        {
            K_FORCE_SHARED(KHashSet);

        public:
            typedef KDelegate<ULONG(const T & Value)> HashFunctionType;
            typedef KDelegate<BOOLEAN(__in const T& KeyOne, __in const T& KeyTwo)> EqualityComparisonFunctionType;

            static NTSTATUS Create(
                __in ULONG size,
                __in HashFunctionType func,
                __in KAllocator & allocator,
                __out SPtr & result)
            {
                result = _new(HASHSET_TAG, allocator) KHashSet(size, func);
                if (result == nullptr)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                if (!NT_SUCCESS(result->Status()))
                {
                    return (KHashSet::SPtr(std::move(result)))->Status();
                }

                return STATUS_SUCCESS;
            }

            static NTSTATUS Create(
                __in ULONG size,
                __in HashFunctionType func,
                __in EqualityComparisonFunctionType equalityComparisonFunction,
                __in KAllocator & allocator,
                __out SPtr & result)
            {
                result = _new(HASHSET_TAG, allocator) KHashSet(size, func, equalityComparisonFunction);
                if (result == nullptr)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                if (!NT_SUCCESS(result->Status()))
                {
                    return (KHashSet::SPtr(std::move(result)))->Status();
                }

                return STATUS_SUCCESS;
            }

            bool ContainsKey(__in T const & value) const
            {
                return values_.contains(value);
            }

            bool TryAdd(__in T const & value)
            {
                try { return values_.insert(value).second; }
                catch (std::bad_alloc const&) { return false; }
            }

            bool TryRemove(__in T const & value)
            {
                return values_.erase(value) != 0;
            }

            ULONG Count() const
            {
                return static_cast<ULONG>(values_.size());
            }

            KSharedPtr<IEnumerator<T>> GetEnumerator() const
            {
                KSharedPtr<IEnumerator<T>> enumeratorSPtr = nullptr;
                NTSTATUS status = Enumerator::Create(*this, enumeratorSPtr);
                THROW_ON_FAILURE(status);

                return enumeratorSPtr;
            }

            bool Equals(KHashSet<T> const & other) const
            {
                return Count() == other.Count() && std::ranges::all_of(values_, [&](auto const& value) {
                    return other.ContainsKey(value);
                });
            }

        private:
            class Enumerator;

            using Set = std::unordered_set<T, HashFunctionType, EqualityComparisonFunctionType>;
            Set values_;

            FAILABLE KHashSet(
                __in ULONG size,
                __in HashFunctionType func);

            FAILABLE KHashSet(
                __in ULONG size,
                __in HashFunctionType func,
                __in EqualityComparisonFunctionType equalityComparisonFunction);
        };

        template<typename T>
        KHashSet<T>::KHashSet(
            __in ULONG size,
            __in HashFunctionType func)
            : KHashSet(size, std::move(func), +[](T const& a, T const& b) -> BOOLEAN { return a == b; })
        {
        }

        template<typename T>
        KHashSet<T>::KHashSet(
            __in ULONG size,
            __in HashFunctionType func,
            __in EqualityComparisonFunctionType equalityComparisonFunction)
            : values_(0, func, equalityComparisonFunction)
        {
            try { values_.reserve(size); }
            catch (std::bad_alloc const&) { this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES); }
        }

        template<typename T>
        KHashSet<T>::~KHashSet()
        {
        }
    }
}
