// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define TEST_DICTIONARYCHANGEHANDLER_TAG 'dcHT'

namespace TStoreTests
{
    template<typename TKey, typename TValue>
    class TestDictionaryChangeHandler :
        public KObject<TestDictionaryChangeHandler<TKey, TValue>>,
        public KShared<TestDictionaryChangeHandler<TKey, TValue>>,
        public IDictionaryChangeHandler<TKey, TValue>
    {
        K_FORCE_SHARED(TestDictionaryChangeHandler)
        K_SHARED_INTERFACE_IMP(IDictionaryChangeHandler)
    public:

    public:
        static ktl::StatusCode Create(
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ IComparer<TValue> & valueComparer,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
        {
            ktl::StatusCode status;

            SPtr output = _new(TEST_DICTIONARYCHANGEHANDLER_TAG, allocator) TestDictionaryChangeHandler(keyComparer, valueComparer);

            if (!output)
            {
                return STATUS_INSUFFICIENT_RESOURCES;
            }

            status = output->Status();
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            result = std::move(output);
            return status;
        }

    public: // IDictionaryChangeHandler methods
        ktl::Awaitable<void> OnAddedAsync(
            /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
            /* [in] */ TKey key,
            /* [in] */ TValue value,
            /* [in] */ std::int64_t sequenceNumber,
            /* [in] */ bool isPrimary) noexcept override
        {
            (void)isPrimary;

            Notification n;
            n.Operation = StoreModificationType::Add;
            n.Key = key;
            n.Value = value;
            n.SequenceNumber = sequenceNumber;

            actualNotifications_->Append(n);
            co_await suspend_never();
        }

        ktl::Awaitable<void> OnUpdatedAsync(
            /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
            /* [in] */ TKey key,
            /* [in] */ TValue value,
            /* [in] */ std::int64_t sequenceNumber,
            /* [in] */ bool isPrimary) noexcept override
        {
            (void)isPrimary;

            Notification n;
            n.Operation = StoreModificationType::Update;
            n.Key = key;
            n.Value = value;
            n.SequenceNumber = sequenceNumber;

            actualNotifications_->Append(n);
            co_await suspend_never();
        }

        ktl::Awaitable<void> OnRemovedAsync(
            /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
            /* [in] */ TKey key,
            /* [in] */ std::int64_t sequenceNumber,
            /* [in] */ bool isPrimary) noexcept override
        {
            (void)sequenceNumber;
            (void)isPrimary;

            Notification n;
            n.Operation = StoreModificationType::Remove;
            n.Key = key;
            n.Value = TValue();
            n.SequenceNumber = sequenceNumber;

            actualNotifications_->Append(n);
            co_await suspend_never();
        }

        ktl::Awaitable<void> OnRebuiltAsync(/* [in] */ Data::IAsyncEnumerator<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>> & enumerableState) noexcept override
        {
            rebuildCallCount_++;

            typename Sort<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>::ComparisonFunctionType compareFunc;
            compareFunc.Bind(this, &TestDictionaryChangeHandler::KeyValueCompareFunc);
            Sort<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>::QuickSort(true, compareFunc, expectedItemsSPtr_);

            // Need to verify immediately because the enumerator is invalidated after this function ends
            std::uint32_t count = 0;

            while (co_await enumerableState.MoveNextAsync(ktl::CancellationToken::None) != false)
            {

                KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> current = enumerableState.GetCurrent();
                KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> expectedItem = (*expectedItemsSPtr_)[count];
                
                std::int64_t currentLSN = current.Value.Key;
                std::int64_t expectedLSN = expectedItem.Value.Key;
                TValue currentValue = current.Value.Value;
                TValue expectedValue = expectedItem.Value.Value;
                
                CODING_ERROR_ASSERT(currentLSN == expectedLSN);
                CODING_ERROR_ASSERT(keyComparerSPtr_->Compare(expectedItem.Key, current.Key) == 0);
                CODING_ERROR_ASSERT(valueComparerSPtr_->Compare(expectedValue, currentValue) == 0);

                count++;
            }

            CODING_ERROR_ASSERT(expectedItemsSPtr_->Count() == count);
            co_return;
        }

    public:
        void AddToExpected(
            /* [in] */ StoreModificationType::Enum operation,
            /* [in] */ TKey key,
            /* [in] */ TValue value,
            /* [in] */ std::int64_t sequenceNumber)
        {
            Notification n;
            n.Operation = operation;
            n.Key = key;
            n.Value = value;
            n.SequenceNumber = sequenceNumber;

            expectedNotifications_->Append(n);
        }

        void AddToExpectedRebuild(/* [in] */ TKey key, /* [in] */ TValue value, /* [in] */ std::int64_t sequenceNumber)
        {
            KeyValuePair<std::int64_t, TValue> item(sequenceNumber, value);
            KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> pair(key, item);
            expectedItemsSPtr_->Append(pair);
        }

        std::uint8_t RebuildCallCount()
        {
            return rebuildCallCount_;
        }

        void ResetRebuildCallCount()
        {
            rebuildCallCount_ = 0;
        }

        void Validate(/* [in][optional] */ bool testSequenceNumbers = true)
        {
            Validate(*expectedNotifications_, *actualNotifications_, testSequenceNumbers);
        }

    private:
        class Notification
        {
        public:
            StoreModificationType::Enum Operation;
            TKey Key;
            TValue Value;
            std::int64_t SequenceNumber;
        };

    private:
        std::int32_t KeyValueCompareFunc(
            /* [in] */ KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> const & itemOne,
            /* [in] */ KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>> const & itemTwo)
        {
            return keyComparerSPtr_->Compare(itemOne.Key, itemTwo.Key);
        }

        void Validate(
            /* [in] */ KSharedArray<Notification> & expected,
            /* [in] */ KSharedArray<Notification> & actual,
            /* [in][optional] */ bool testSequenceNumbers = true)
        {
            CODING_ERROR_ASSERT(actual.Count() == expected.Count());

            for (std::uint32_t i = 0; i < expected.Count(); i++)
            {
                auto expectedNotification = expected[i];
                auto actualNotification = actual[i];
                
                CODING_ERROR_ASSERT(expectedNotification.Operation == actualNotification.Operation);
                CODING_ERROR_ASSERT(!testSequenceNumbers || expectedNotification.SequenceNumber == actualNotification.SequenceNumber);
                CODING_ERROR_ASSERT(keyComparerSPtr_->Compare(expectedNotification.Key, actualNotification.Key) == 0);
                CODING_ERROR_ASSERT(valueComparerSPtr_->Compare(expectedNotification.Value, actualNotification.Value) == 0);
            }
        }

    private:
        TestDictionaryChangeHandler(/* [in] */ IComparer<TKey> & keyComparer, /* [in] */ IComparer<TValue> & valueComparer);
        KSharedPtr<IComparer<TKey>> keyComparerSPtr_;
        KSharedPtr<IComparer<TValue>> valueComparerSPtr_;
        
        KSharedPtr<KSharedArray<Notification>> expectedNotifications_;
        KSharedPtr<KSharedArray<Notification>> actualNotifications_;

        KSharedPtr<KSharedArray<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>> expectedItemsSPtr_;
        std::uint8_t rebuildCallCount_ = 0;
    };
    
    template<typename TKey, typename TValue>
    TestDictionaryChangeHandler<TKey, TValue>::TestDictionaryChangeHandler(/* [in] */ IComparer<TKey> & keyComparer, /* [in] */ IComparer<TValue> & valueComparer) :
        keyComparerSPtr_(&keyComparer),
        valueComparerSPtr_(&valueComparer)
    {
        expectedNotifications_ = _new(TEST_DICTIONARYCHANGEHANDLER_TAG, this->GetThisAllocator()) KSharedArray<Notification>();
        actualNotifications_ = _new(TEST_DICTIONARYCHANGEHANDLER_TAG, this->GetThisAllocator()) KSharedArray<Notification>();
        expectedItemsSPtr_ = _new(TEST_DICTIONARYCHANGEHANDLER_TAG, this->GetThisAllocator()) KSharedArray<KeyValuePair<TKey, KeyValuePair<std::int64_t, TValue>>>();
    }

    template<typename TKey, typename TValue>
    TestDictionaryChangeHandler<TKey, TValue>::~TestDictionaryChangeHandler()
    {
    }
}
