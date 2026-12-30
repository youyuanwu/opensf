// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define CONCURRENTDICTIONARY_TAG 'stDC'

namespace Data
{
    namespace Utilities
    {
        // This is a mock concurrent dictionary.
        // TODO: Actual implementation will need to support key_equal function / equalscomparer to be passed in.
        // TODO: Const correctness.
        template<typename TKey,
                 typename TValue,
                 typename Hash = KDelegate<std::uint32_t(const TKey&)>,
                 typename KeyComparer = KSharedPtr<IComparer<TKey>>>
        class ConcurrentDictionary sealed : public IDictionary<TKey, TValue>
        {
            K_FORCE_SHARED(ConcurrentDictionary)

        private:
            class Enumerator : public IEnumerator<KeyValuePair<TKey, TValue>>
            {
                K_FORCE_SHARED(Enumerator)

            public:
                static ktl::StatusCode Create(
                    /* [in] */ KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> & enumerator,
                    /* [in] */ KAllocator & allocator,
                    /* [out] */ KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> & result)
                {
                    if (enumerator == nullptr)
                    {
                        return STATUS_INVALID_PARAMETER;
                    }

                    result = _new(CONCURRENTDICTIONARY_TAG, allocator) Enumerator(enumerator);
                    if (!result)
                    {
                        return STATUS_INSUFFICIENT_RESOURCES;
                    }

                    return STATUS_SUCCESS;
                }

            private:
                Enumerator(/* [in] */ KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> & enumerator)
                    : enumerator_(enumerator)
                {
                }

            public:
                KeyValuePair<TKey, TValue> Current()
                {
                    return enumerator_->Current();
                }

                bool MoveNext()
                {
                    return enumerator_->MoveNext();
                }

            private:
                KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> enumerator_;
            };

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                KSharedPtr<IComparer<TKey>> keyComparer;
                status = DefaultKeyComparer::Create(allocator, keyComparer);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                return Create(DefaultConcurrencyLevel,
                              DefaultInitialCapacity,
                              DefaultHash,
                              keyComparer,
                              allocator,
                              result);
            }

            static ktl::StatusCode Create(
                /* [in] */ KeyComparer const & keyComparer,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                return Create(DefaultConcurrencyLevel,
                              DefaultInitialCapacity,
                              DefaultHash,
                              keyComparer,
                              allocator,
                              result);
            }

            static ktl::StatusCode Create(
                /* [in] */ int concurrencyLevel,
                /* [in] */ int capacity,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                KSharedPtr<IComparer<TKey>> keyComparer;
                status = DefaultKeyComparer::Create(allocator, keyComparer);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                return Create(concurrencyLevel,
                              capacity,
                              DefaultHash,
                              keyComparer,
                              allocator,
                              result);
            }

            static ktl::StatusCode Create(
                /* [in] */ int concurrencyLevel,
                /* [in] */ int capacity,
                /* [in] */ KeyComparer const & keyComparer,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                return Create(concurrencyLevel,
                              capacity,
                              DefaultHash,
                              keyComparer,
                              allocator,
                              result);
            }

            static ktl::StatusCode Create(
                /* [in] */ int concurrencyLevel,
                /* [in] */ int capacity,
                /* [in] */ Hash const & hashFunc,
                /* [in] */ KeyComparer const & keyComparerFunc,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(CONCURRENTDICTIONARY_TAG, allocator) ConcurrentDictionary(concurrencyLevel,
                                                                                             capacity,
                                                                                             hashFunc,
                                                                                             keyComparerFunc,
                                                                                             allocator);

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
                return skipList_->Count;
            }

            bool ContainsKey(/* [in] */ TKey const & key) const override
            {
                return skipList_->ContainsKey(key);
            }

            void Add(
                /* [in] */ TKey const & key,
                /* [in] */ TValue const & value) override
            {
                bool succeeded = TryAdd(key, value);
                ASSERT_IFNOT(succeeded, "Failed to add key and value. Key already exists.");
            }

            void Clear() override
            {
                skipList_->Clear();
            }

            KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const override
            {
                ktl::StatusCode status;
                KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> skiplistEnumerator;
                status = ConcurrentSkipList<TKey, TValue>::Enumerator::Create(skipList_, skiplistEnumerator);
                if (!ktl::status::succeeded(status))
                {
                    return nullptr;
                }

                KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> output;
                status = Enumerator::Create(skiplistEnumerator, this->GetThisAllocator(), output);
                if (!ktl::status::succeeded(status))
                {
                    return nullptr;
                }

                return output;
            }

            bool Remove(/* [in] */ TKey const & key) override
            {
                TValue value;
                return TryRemove(key, value);
            }

            bool TryGetValue(
                /* [in] */ TKey const & key,
                /* [out] */ TValue & value) const override
            {
                return skipList_->TryGetValue(key, value);
            }

            __declspec(property(get = get_IsEmpty)) bool IsEmpty;
            bool ConcurrentDictionary::get_IsEmpty() const
            {
                return skipList_->IsEmpty;
            }

            bool TryAdd(
                /* [in] */ TKey const & key,
                /* [in] */ TValue const & value)
            {
                return skipList_->TryAdd(key, value);
            }

            TValue AddOrUpdate(
                /* [in] */ TKey const & key,
                /* [in] */ TValue const & value,
                /* [in] */ KDelegate<TValue(TKey const &, TValue const &)> updateValueFactory)
            {
                return skipList_->AddOrUpdate(key, value, updateValueFactory);
            }

            TValue GetOrAdd(
                /* [in] */ TKey const & key,
                /* [in] */ TValue const & value)
            {
                return skipList_->GetOrAdd(key, value);
            }

            TValue GetOrAdd(
                /* [in] */ TKey const & key,
                /* [in] */ KDelegate<TValue(TKey const &)> valueFactory)
            {
                auto factory = [&] (/* [in] */ TKey const &)
                {
                    return valueFactory(key);
                };
                return skipList_->GetOrAdd(key, factory);
            }

            bool TryRemove(
                /* [in] */ TKey const & key,
                /* [out] */ TValue & value)
            {
                return skipList_->TryRemove(key, value);
            }

            bool TryUpdate(
                /* [in] */ TKey const & key,
                /* [in] */ TValue const & newValue,
                /* [in] */ TValue const & comparisonValue)
            {
                auto valueEqualFunc = [&] (
                    /* [in] */ TValue const & lhs,
                    /* [in] */ TValue const & rhs)
                {
                    return lhs == rhs;
                };
                return skipList_->TryUpdate(key,
                                            newValue,
                                            comparisonValue,
                                            valueEqualFunc);
            }

        private:
            template <typename KeyType>
            static std::uint32_t DefaultHash(/* [in] */ KeyType const & key)
            {
                return K_DefaultHashFunction(key);
            }

            template <>
            static std::uint32_t DefaultHash(/* [in] */ int const & key)
            {
                return K_DefaultHashFunction(std::int64_t(key));
            }

            template <typename KeyType>
            static int DefaultComparer(
                /* [in] */ KeyType const & lhs,
                /* [in] */ KeyType const & rhs)
            {
                return lhs < rhs ? -1 : lhs > rhs ? 1 : 0;
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KUriView const & lhs,
                /* [in] */ KUriView const & rhs)
            {
                const KStringView& v1 = lhs.Get(KUriView::eRaw);
                const KStringView& v2 = rhs.Get(KUriView::eRaw);
                return v1.Compare(v2);
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KUri::SPtr const & lhs,
                /* [in] */ KUri::SPtr const & rhs)
            {
                return *lhs < *rhs ? -1 : *lhs > *rhs ? 1 : 0;
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KUri::CSPtr const & lhs,
                /* [in] */ KUri::CSPtr const & rhs)
            {
                return *lhs < *rhs ? -1 : *lhs > *rhs ? 1 : 0;
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KString::SPtr const & lhs,
                /* [in] */ KString::SPtr const & rhs)
            {
                return lhs->Compare(*rhs);
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KString::CSPtr const & lhs,
                /* [in] */ KString::CSPtr const & rhs)
            {
                return lhs->Compare(*rhs);
            }

            template <>
            static int DefaultComparer(
                /* [in] */ KStringView const & lhs,
                /* [in] */ KStringView const & rhs)
            {
                return lhs.Compare(rhs);
            }

            class DefaultKeyComparer
                : public KObject<DefaultKeyComparer>
                , public KShared<DefaultKeyComparer>
                , public IComparer<TKey>
            {
                K_FORCE_SHARED(DefaultKeyComparer)
                K_SHARED_INTERFACE_IMP(IComparer)

            public:
                static ktl::StatusCode Create(
                    /* [in] */ KAllocator & allocator,
                    /* [out] */ KSharedPtr<IComparer<TKey>> & result)
                {
                    result = _new(CONCURRENTDICTIONARY_TAG, allocator) DefaultKeyComparer();
                    if (!result)
                    {
                        return STATUS_INSUFFICIENT_RESOURCES;
                    }

                    return STATUS_SUCCESS;
                }

                int Compare(
                    /* [in] */ TKey const & lhs,
                    /* [in] */ TKey const & rhs) const override
                {
                    return DefaultComparer(lhs, rhs);
                }
            };

        private:
            FAILABLE ConcurrentDictionary(
                /* [in] */ std::uint32_t concurrencyLevel,
                /* [in] */ std::uint32_t capacity,
                /* [in] */ Hash const & hashFunc,
                /* [in] */ KeyComparer const & keyComparerFunc,
                /* [in] */ KAllocator & allocator);

        public:
            static const std::uint32_t DefaultConcurrencyLevel = 16;
            static const std::uint32_t DefaultInitialCapacity = 16;

        private:
            mutable Hash hashFunc_;
            KeyComparer keyComparerFunc_;
            KSharedPtr<ConcurrentSkipList<TKey, TValue>> skipList_;
        };

        class Comparer
        {
        public:
            static bool Compare(/* [in] */ KUri::CSPtr const & itemOne, /* [in] */ KUri::CSPtr const & itemTwo)
            {
                return itemOne->Compare(*itemTwo);
            }
        };

        template<typename TKey,
                 typename TValue,
                 typename Hash,
                 typename KeyComparer>
        ConcurrentDictionary<TKey, TValue, Hash, KeyComparer>::Enumerator::~Enumerator()
        {
        }

        template<typename TKey,
                 typename TValue,
                 typename Hash,
                 typename KeyComparer>
        ConcurrentDictionary<TKey, TValue, Hash, KeyComparer>::DefaultKeyComparer::DefaultKeyComparer()
        {
        }

        template<typename TKey,
                 typename TValue,
                 typename Hash,
                 typename KeyComparer>
        ConcurrentDictionary<TKey, TValue, Hash, KeyComparer>::DefaultKeyComparer::~DefaultKeyComparer()
        {
        }

        template<typename TKey,
                 typename TValue,
                 typename Hash,
                 typename KeyComparer>
        ConcurrentDictionary<TKey, TValue, Hash, KeyComparer>::ConcurrentDictionary(
            /* [in] */ std::uint32_t concurrencyLevel,
            /* [in] */ std::uint32_t capacity,
            /* [in] */ Hash const & hashFunc,
            /* [in] */ KeyComparer const & keyComparerFunc,
            /* [in] */ KAllocator & allocator)
            : hashFunc_(hashFunc),
              keyComparerFunc_(keyComparerFunc)
        {
            static_cast<void>(concurrencyLevel);
            static_cast<void>(capacity);

            ktl::StatusCode status;
            status = ConcurrentSkipList<TKey, TValue>::Create(keyComparerFunc, allocator, skipList_);
            this->SetConstructorStatus(status);
        }

        template<typename TKey,
                 typename TValue,
                 typename Hash,
                 typename KeyComparer>
        ConcurrentDictionary<TKey, TValue, Hash, KeyComparer>::~ConcurrentDictionary()
        {
        }
    }
}
