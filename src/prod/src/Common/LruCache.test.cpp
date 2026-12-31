// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/LruCache.h"
#include <stddef.h>
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/Atomics.h"
#include "Common/Config.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Random.h"
#include "Common/Stopwatch.h"
#include "Common/StringLiteral.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    StringLiteral const TraceComponent("LruCacheTest");

    class LruCacheTest
    {
    protected:
        static const int MinKeyLength = 64;
        static const int MaxKeyLength = 128;
        static const int SmallTimeoutInMilliseconds = 1000;
        static const int LargeTimeoutInMilliseconds = 10 * 1000;

        class TestCacheEntry;
        class MultiThreadWorkerAsyncOperation;

        typedef std::shared_ptr<TestCacheEntry> TestCacheEntrySPtr;
        typedef LruCache<std::wstring, TestCacheEntry> TestCache;

        LruCacheTest() { expect(TestcaseSetup()) << fatal; }
        bool TestcaseSetup();

        void PerfTestHelper(
            int operationCount, 
            std::size_t capacity,
            bool enableTrim);

        static std::wstring GetRandomKey(Random &);
        void SyncTryPut(TestCache &, std::wstring const & key, bool expectedSuccess);
        void SyncTryPut(TestCache &, std::wstring const & key, int version, bool expectedSuccess);
        void SyncTryGet(TestCache &, std::wstring const & key, bool expectedSuccess);
        void SyncTryRemove(TestCache &, std::wstring const & key, bool expectedSuccess);
        void SyncAddRemoveHelper(TestCache &, int keyCount);
        void ClearTestHelper(int keyCount);
    };

    // *** Testcase helper classes

    class LruCacheTest::TestCacheEntry : public LruCacheEntryBase<std::wstring>
    {
    public:
        explicit TestCacheEntry(std::wstring const & key)
            : LruCacheEntryBase(key)
            , version_(0) 
            , value_()
        { 
        }

        explicit TestCacheEntry(std::wstring && key)
            : LruCacheEntryBase(std::move(key))
            , version_(0) 
            , value_()
        { 
        }

        TestCacheEntry(std::wstring const & key, int version)
            : LruCacheEntryBase(key)
            , version_(version) 
            , value_(key)
        { }

        TestCacheEntry(std::wstring const & key, std::wstring const & value, int version)
            : LruCacheEntryBase(key)
            , version_(version) 
            , value_(value)
        { }

        static std::size_t GetHash(std::wstring const & key) { return StringUtility::GetHash(key); }
        static bool AreEqualKeys(std::wstring const & left, std::wstring const & right) { return left == right; }
        static bool ShouldUpdateUnderLock(TestCacheEntry const & existing, TestCacheEntry const & incoming) 
        { 
            if (incoming.version_ == 0 && existing.version_ == 0)
            {
                return true;
            }

            return (incoming.version_ > existing.version_); 
        }

        std::wstring GetValue() const { return value_; }

    private:
        int version_;
        std::wstring value_;
    };

    class LruCacheTest::MultiThreadWorkerAsyncOperation : public AsyncOperation
    {
    public:
        MultiThreadWorkerAsyncOperation(
            TestCache & cache,
            Random & rand,
            atomic_long & nextVersion,
            int workerId,
            std::wstring const & key,
            int targetWaiterCount,
            int targetIterations,
            atomic_long & iteration,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent)
            : AsyncOperation(callback, parent)
            , cache_(cache)
            , rand_(rand)
            , nextVersion_(nextVersion)
            , workerId_(workerId)
            , key_(key)
            , targetWaiterCount_(targetWaiterCount)
            , targetIterations_(targetIterations)
            , iteration_(iteration)
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation)
        {
            return AsyncOperation::End<MultiThreadWorkerAsyncOperation>(operation)->Error;
        }

        virtual void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            this->StartTryGet(thisSPtr);
        }

    private:
        static constexpr int FirstWaiterDelayInMilliseconds = 300;
        static const int MinWaiterTimeoutInMilliseconds = 10;
        static const int MaxWaiterTimeoutInMilliseconds = 1000;

        TimeSpan GetRandomTimeout()
        {
            auto timeout = TimeSpan::MaxValue;
            if (rand_.Next() % 2 == 0)
            {
                timeout = TimeSpan::FromMilliseconds(rand_.Next(
                    MinWaiterTimeoutInMilliseconds, 
                    MaxWaiterTimeoutInMilliseconds));
            }

            return timeout;
        }

        void StartTryGet(AsyncOperationSPtr const & thisSPtr)
        {
            auto timeout = this->GetRandomTimeout();

            Trace.WriteInfo(
                TraceComponent, 
                "BeginTryGet(key={0}, worker={1}): timeout={2}",
                key_,
                workerId_,
                timeout);

            auto operation = cache_.BeginTryGet(
                key_,
                timeout,
                [this](AsyncOperationSPtr const & operation){ this->OnTryGetCompleted(operation, false); },
                thisSPtr);
            this->OnTryGetCompleted(operation, true);
        }

        void OnTryGetCompleted(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
        {
            if (operation->CompletedSynchronously != expectedCompletedSynchronously) { return; }

            auto const & thisSPtr = operation->Parent;

            bool isFirstWaiter = false;
            TestCacheEntrySPtr entry;

            auto error = cache_.EndTryGet(operation, isFirstWaiter, entry);

            Trace.WriteInfo(
                TraceComponent, 
                "EndTryGet(key={0} worker={1}): error={2} isFirst={3}",
                key_,
                workerId_,
                error,
                isFirstWaiter);

            if (error.IsSuccess())
            {
                if (isFirstWaiter)
                {
                    this->ProcessFirstWaiterOnGet(thisSPtr);
                }
                else
                {
                    this->ProcessEntryOnGet(thisSPtr, entry);
                }
            }
            else if (error.IsError(ErrorCodeValue::Timeout))
            {
                this->StartTryGet(thisSPtr);
            }
            else
            {
                this->TryComplete(thisSPtr, error);
            }
        }

        void ProcessFirstWaiterOnGet(AsyncOperationSPtr const & thisSPtr)
        {
            auto iteration = iteration_.load();
            auto waiterCount = cache_.GetWaiterCount(key_);
            if (iteration < targetIterations_ && waiterCount < targetWaiterCount_)
            {
                Trace.WriteInfo(
                    TraceComponent, 
                    "Wait-OnGet(key={0} worker={1}): waiters={2}/{3} iteration={4}",
                    key_,
                    workerId_,
                    waiterCount,
                    targetWaiterCount_,
                    iteration);

                std::this_thread::sleep_for(std::chrono::milliseconds(FirstWaiterDelayInMilliseconds));
                Threadpool::Post([this, thisSPtr]{ this->ProcessFirstWaiterOnGet(thisSPtr); });
                return;
            }

            auto entry = std::make_shared<TestCacheEntry>(key_, wformatString("worker-{0}-OnGet", workerId_), ++nextVersion_);

            bool success = cache_.TryPutOrGet(entry);

            Trace.WriteInfo(
                TraceComponent, 
                "TryPut-OnGet(key={0} worker={1}): value={2} success={3}",
                key_,
                workerId_,
                entry->GetValue(),
                success);

            if (success)
            {
                this->ProcessEntryOnGet(thisSPtr, entry);
            }
            else
            {
                this->TryComplete(thisSPtr, ErrorCodeValue::OperationFailed);
            }
        }

        void ProcessEntryOnGet(AsyncOperationSPtr const & thisSPtr, TestCacheEntrySPtr const & entry)
        {
            auto timeout = this->GetRandomTimeout();

            Trace.WriteInfo(
                TraceComponent, 
                "BeginTryInvalidate(key={0} worker={1}): value={2} timeout={3}",
                key_,
                workerId_,
                entry->GetValue(),
                timeout);

            auto operation = cache_.BeginTryInvalidate(
                entry,
                timeout,
                [this](AsyncOperationSPtr const & operation){ this->OnTryInvalidateCompleted(operation, false); },
                thisSPtr);
            this->OnTryInvalidateCompleted(operation, true);
        }

        void OnTryInvalidateCompleted(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
        {
            if (operation->CompletedSynchronously != expectedCompletedSynchronously) { return; }

            auto const & thisSPtr = operation->Parent;

            bool isFirstWaiter = false;
            TestCacheEntrySPtr entry;

            auto error = cache_.EndTryInvalidate(operation, isFirstWaiter, entry);

            Trace.WriteInfo(
                TraceComponent, 
                "EndTryInvalidate(key={0} worker={1}): error={2} isFirst={3}",
                key_,
                workerId_,
                error,
                isFirstWaiter);

            if (error.IsSuccess())
            {
                if (isFirstWaiter)
                {
                    this->ProcessFirstWaiterOnInvalidate(thisSPtr);
                }
                else
                {
                    this->ProcessEntryOnInvalidate(thisSPtr, entry);
                }
            }
            else if (error.IsError(ErrorCodeValue::Timeout))
            {
                this->StartTryGet(thisSPtr);
            }
            else
            {
                this->TryComplete(thisSPtr, error);
            }
        }

        void ProcessFirstWaiterOnInvalidate(AsyncOperationSPtr const & thisSPtr)
        {
            auto iteration = iteration_.load();
            auto waiterCount = cache_.GetWaiterCount(key_);
            if (iteration < targetIterations_ && waiterCount < targetWaiterCount_)
            {
                Trace.WriteInfo(
                    TraceComponent, 
                    "Wait-OnInvalidate(key={0} worker={1}): waiters={2}/{3} iteration={4}",
                    key_,
                    workerId_,
                    waiterCount,
                    targetWaiterCount_,
                    iteration);

                std::this_thread::sleep_for(std::chrono::milliseconds(FirstWaiterDelayInMilliseconds));
                Threadpool::Post([this, thisSPtr]{ this->ProcessFirstWaiterOnInvalidate(thisSPtr); });
                return;
            }

            auto entry = std::make_shared<TestCacheEntry>(key_, wformatString("worker-{0}-OnInvalidate", workerId_), ++nextVersion_);

            bool success = cache_.TryPutOrGet(entry);

            Trace.WriteInfo(
                TraceComponent, 
                "TryPut-OnInvalidate(key={0} worker={1}): value={2} success={3} iteration={4}",
                key_,
                workerId_,
                entry->GetValue(),
                success,
                iteration_.load());

            if (success)
            {
                ++iteration_;

                this->StartIterationOrComplete(thisSPtr);
            }
            else
            {
                this->TryComplete(thisSPtr, ErrorCodeValue::OperationFailed);
            }
        }

        void ProcessEntryOnInvalidate(AsyncOperationSPtr const & thisSPtr, TestCacheEntrySPtr const & entry)
        {
            Trace.WriteInfo(
                TraceComponent, 
                "Invalidated(key={0} worker={1}): entry={2}",
                key_,
                workerId_,
                entry->GetValue());

            this->StartIterationOrComplete(thisSPtr);
        }

        void StartIterationOrComplete(AsyncOperationSPtr const & thisSPtr)
        {
            auto iteration = iteration_.load();

            Trace.WriteInfo(
                TraceComponent, 
                "FinishIteration(key={0} worker={1}): iteration={2}/{3}",
                key_,
                workerId_,
                iteration,
                targetIterations_);

            if (iteration < targetIterations_)
            {
                this->StartTryGet(thisSPtr);
            }
            else
            {
                this->TryComplete(thisSPtr, ErrorCodeValue::Success);
            }
        }

        TestCache & cache_;
        Random & rand_;
        atomic_long & nextVersion_;
        int workerId_;
        std::wstring key_;
        std::size_t targetWaiterCount_;
        int targetIterations_;
        atomic_long & iteration_;
    };

    // *** Test helper functions








    // Basic add/get/remove cycle on N cache entries.
    // Verification occurs after each operation.
    //
    namespace LruCacheTestSuite
    {
    struct Cases : LruCacheTest
    {
        void SyncAddRemoveTest();
        void SyncAddRemoveTest2();
        void ConditionalAddTest();
        void CacheLimitTest();
        void CacheLimitTest2();
        void MultiThreadTest();
        void ClearTest();
        void PerfTest();
    };

    void Cases::SyncAddRemoveTest()
    {
        std::size_t cacheLimit = 0;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        for (auto ix=1; ix<=32; ix*=2)
        {
            SyncAddRemoveHelper(cache, ix);
        }
    }

    // Same as SyncAddRemoveTest but with eviction
    // enabled (non-zero cache limit) and 
    // additional consistency verification
    // between the cache and eviction list counts.
    //
    void Cases::SyncAddRemoveTest2()
    {
        std::size_t cacheLimit = 32;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        for (auto ix=1; ix<=32; ix*=2)
        {
            SyncAddRemoveHelper(cache, ix);
        }
    }

    // Tests versioning of cache entries using ShouldUpdateUnderLock()
    //
    void Cases::ConditionalAddTest()
    {
        std::size_t cacheLimit = 0;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        auto key1 = L"aa";
        auto key2 = L"bb";
        auto key3 = L"cc";

        SyncTryPut(cache, key1, 1, true);
        SyncTryPut(cache, key1, 2, true);
        SyncTryPut(cache, key1, 1, false);
        SyncTryPut(cache, key1, 2, false);
        
        SyncTryGet(cache, key1, true);

        SyncTryPut(cache, key2, 1, true);
        SyncTryPut(cache, key2, 2, true);
        SyncTryPut(cache, key2, 2, false);
        SyncTryPut(cache, key2, 1, false);

        SyncTryGet(cache, key1, true);
        SyncTryGet(cache, key2, true);

        SyncTryPut(cache, key3, 5, true);
        SyncTryPut(cache, key3, 4, false);
        SyncTryPut(cache, key3, 3, false);
        SyncTryPut(cache, key1, 3, true);
        SyncTryPut(cache, key2, 3, true);

        SyncTryGet(cache, key1, true);
        SyncTryGet(cache, key2, true);
        SyncTryGet(cache, key3, true);
    }

    // Tests cache limit maintenance.
    // New entries go to head of LRU list.
    // Removal happens at tail of LRU list.
    //
    void Cases::CacheLimitTest()
    {
        std::size_t cacheLimit = 5;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        SyncTryPut(cache, L"aa", true);
        SyncTryPut(cache, L"bb", true);
        SyncTryPut(cache, L"cc", true);
        SyncTryPut(cache, L"dd", true);
        SyncTryPut(cache, L"ee", true);

        SyncTryGet(cache, L"ee", true);
        SyncTryGet(cache, L"dd", true);
        SyncTryGet(cache, L"cc", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);

        SyncTryPut(cache, L"ff", true);
        SyncTryGet(cache, L"ff", true);
        SyncTryGet(cache, L"dd", true);
        SyncTryGet(cache, L"cc", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);
        SyncTryGet(cache, L"ee", false);

        SyncTryPut(cache, L"gg", true);
        SyncTryGet(cache, L"dd", true);
        SyncTryGet(cache, L"cc", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);
        SyncTryGet(cache, L"gg", true);
        SyncTryGet(cache, L"ee", false);
        SyncTryGet(cache, L"ff", false);

        SyncTryPut(cache, L"hh", true);
        SyncTryGet(cache, L"cc", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);
        SyncTryGet(cache, L"gg", true);
        SyncTryGet(cache, L"hh", true);
        SyncTryGet(cache, L"ee", false);
        SyncTryGet(cache, L"ff", false);
        SyncTryGet(cache, L"dd", false);

        SyncTryPut(cache, L"ii", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);
        SyncTryGet(cache, L"gg", true);
        SyncTryGet(cache, L"hh", true);
        SyncTryGet(cache, L"ii", true);
        SyncTryGet(cache, L"ee", false);
        SyncTryGet(cache, L"ff", false);
        SyncTryGet(cache, L"dd", false);
        SyncTryGet(cache, L"cc", false);

        SyncTryPut(cache, L"jj", true);
        SyncTryPut(cache, L"kk", true);
        SyncTryPut(cache, L"ll", true);
        SyncTryGet(cache, L"hh", true);
        SyncTryGet(cache, L"ii", true);
        SyncTryGet(cache, L"jj", true);
        SyncTryGet(cache, L"kk", true);
        SyncTryGet(cache, L"ll", true);
        SyncTryGet(cache, L"ee", false);
        SyncTryGet(cache, L"ff", false);
        SyncTryGet(cache, L"dd", false);
        SyncTryGet(cache, L"cc", false);
        SyncTryGet(cache, L"bb", false);
        SyncTryGet(cache, L"aa", false);
        SyncTryGet(cache, L"gg", false);
    }
    
    // Tests cache limit maintenance.
    // Updates of existing elements should not
    // cause any eviction.
    //
    void Cases::CacheLimitTest2()
    {
        std::size_t cacheLimit = 5;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        SyncTryPut(cache, L"aa", true);
        SyncTryPut(cache, L"bb", true);
        SyncTryPut(cache, L"cc", true);
        SyncTryPut(cache, L"dd", true);
        SyncTryPut(cache, L"ee", true);

        SyncTryGet(cache, L"ee", true);
        SyncTryGet(cache, L"dd", true);
        SyncTryGet(cache, L"cc", true);
        SyncTryGet(cache, L"bb", true);
        SyncTryGet(cache, L"aa", true);

        for (auto ix=0; ix<5; ++ix)
        {
            SyncTryPut(cache, L"aa", true);
            SyncTryGet(cache, L"ee", true);
            SyncTryGet(cache, L"dd", true);
            SyncTryGet(cache, L"cc", true);
            SyncTryGet(cache, L"bb", true);
            SyncTryGet(cache, L"aa", true);
        }

        for (auto ix=0; ix<5; ++ix)
        {
            SyncTryPut(cache, L"bb", true);
            SyncTryGet(cache, L"ee", true);
            SyncTryGet(cache, L"dd", true);
            SyncTryGet(cache, L"cc", true);
            SyncTryGet(cache, L"bb", true);
            SyncTryGet(cache, L"aa", true);
        }

        for (auto ix=0; ix<5; ++ix)
        {
            SyncTryPut(cache, L"cc", true);
            SyncTryGet(cache, L"ee", true);
            SyncTryGet(cache, L"dd", true);
            SyncTryGet(cache, L"cc", true);
            SyncTryGet(cache, L"bb", true);
            SyncTryGet(cache, L"aa", true);
        }

        for (auto ix=0; ix<5; ++ix)
        {
            SyncTryPut(cache, L"dd", true);
            SyncTryGet(cache, L"ee", true);
            SyncTryGet(cache, L"dd", true);
            SyncTryGet(cache, L"cc", true);
            SyncTryGet(cache, L"bb", true);
            SyncTryGet(cache, L"aa", true);
        }

        for (auto ix=0; ix<5; ++ix)
        {
            SyncTryPut(cache, L"ee", true);
            SyncTryGet(cache, L"ee", true);
            SyncTryGet(cache, L"dd", true);
            SyncTryGet(cache, L"cc", true);
            SyncTryGet(cache, L"bb", true);
            SyncTryGet(cache, L"aa", true);
        }
    }

    // Tests multi-threaded use of cache using asynchronous
    // TryGet/TryInvalidat APIs.
    //
    // Each worker runs a TryGet/(TryPut)/TryInvalidate loop
    // over N iterations in parallel with multiple other workers.
    //
    // Workers use random timeouts for each TryGet/TryInvalidate operation.
    //
    void Cases::MultiThreadTest()
    {
        int workerCount = 18;
        int keyCount = 10;
        int targetWaiterCount = workerCount / 3;
        int targetIterations = 20;

        ManualResetEvent event(false);
        Random rand(static_cast<int>(DateTime::Now().Ticks));
        atomic_long nextVersion(0);

        std::vector<std::shared_ptr<atomic_long>> iterationCounters;
        for (auto ix=0; ix<keyCount; ++ix)
        {
            iterationCounters.push_back(std::make_shared<atomic_long>(0));
        }

        std::size_t cacheLimit = 0;
        std::size_t bucketCount = 128;

        TestCache cache(cacheLimit, bucketCount);

        atomic_long pendingThreadCount(workerCount * keyCount);
        atomic_long failureCount(0);

        for (auto ix=0; ix<keyCount; ++ix)
        {
            auto key = GetRandomKey(rand);

            for (auto jx=0; jx<workerCount; ++jx)
            {
                AsyncOperation::CreateAndStart<MultiThreadWorkerAsyncOperation>(
                    cache,
                    rand,
                    nextVersion,
                    jx,
                    key,
                    targetWaiterCount,
                    targetIterations,
                    *(iterationCounters[ix]),
                    [&](AsyncOperationSPtr const & operation) 
                    { 
                        auto error = MultiThreadWorkerAsyncOperation::End(operation);

                        if (!error.IsSuccess())
                        {
                            ++failureCount;
                        }

                        if (--pendingThreadCount == 0)
                        {
                            event.Set(); 
                        }
                    },
                    AsyncOperationSPtr());
            }
        }

        event.WaitOne();
        expect(failureCount.load() == 0) << Common::formatString("failures = {0}", failureCount.load()) << fatal;
    }

    void Cases::ClearTest()
    {
        for (auto ix=1; ix<=20; ++ix)
        {
            ClearTestHelper(ix);
        }
    }

    // Tests that when the cache destructs, all cache
    // entries will also destruct by verifying the
    // ref-counts of cached entries
    //

    const bool IsPerfTestEnabled = true;

    void Cases::PerfTest()
    {
        if (!IsPerfTestEnabled)
        {
            Trace.WriteWarning(
                TraceComponent, 
                "PerfTest disabled");

            return;
        }

        for (auto ix=1000; ix<=1024000; ix*=2)
        {
            PerfTestHelper(
                ix, 
                8000,
                false);
        }
    }

    static const boost::ut::suite<"LruCacheTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
        "LruCacheTestSuite/SyncAddRemoveTest"_test = [] { Cases().SyncAddRemoveTest(); };
        "LruCacheTestSuite/SyncAddRemoveTest2"_test = [] { Cases().SyncAddRemoveTest2(); };
        "LruCacheTestSuite/ConditionalAddTest"_test = [] { Cases().ConditionalAddTest(); };
        "LruCacheTestSuite/CacheLimitTest"_test = [] { Cases().CacheLimitTest(); };
        "LruCacheTestSuite/CacheLimitTest2"_test = [] { Cases().CacheLimitTest2(); };
        "LruCacheTestSuite/MultiThreadTest"_test = [] { Cases().MultiThreadTest(); };
        "LruCacheTestSuite/ClearTest"_test = [] { Cases().ClearTest(); };
        boost::ut::tag("manual") / "LruCacheTestSuite/PerfTest"_test = [] { Cases().PerfTest(); };
    };
    }

    bool LruCacheTest::TestcaseSetup()
    {
        Config cfg;
        return true;
    }
    std::wstring LruCacheTest::GetRandomKey(Random & rand)
    {
        int minDataLength = MinKeyLength;
        int maxDataLength = MaxKeyLength;

        int datalen = rand.Next(minDataLength, maxDataLength);
        std::wstring key;
        for (auto jx=0; jx<datalen; ++jx)
        {
            key.push_back((wchar_t)(rand.Next((int)'a', (int)'z')));
        }
        return key;
    }
    void LruCacheTest::SyncTryPut(TestCache & cache, std::wstring const & key, bool expectedSuccess)
    {
        SyncTryPut(cache, key, 0, expectedSuccess);
    }
    void LruCacheTest::SyncTryPut(TestCache & cache, std::wstring const & key, int version, bool expectedSuccess)
    {
        auto entry = std::make_shared<TestCacheEntry>(key, version);

        auto originalEntry = entry;

        bool success = cache.TryPutOrGet(entry);

        if (success)
        {
            expect(entry == originalEntry) << Common::formatString("TryPut({0}): {1}, {2}", key, entry.get(), originalEntry.get()) << fatal;
        }
        else
        {
            expect(entry != originalEntry) << Common::formatString("TryPut({0}): {1}, {2}", key, entry.get(), originalEntry.get()) << fatal;
        }

        expect(key == entry->GetKey() && success == expectedSuccess) << Common::formatString("TryPut({0}, {1}): {2}, {3}", key, expectedSuccess, entry->GetKey(), success) << fatal;

        if (expectedSuccess)
        {
            expect(entry.use_count() == 3) << Common::formatString("TryPut({0}) use_count({1}) != 3", key, entry.use_count()) << fatal;
        }
    }
    void LruCacheTest::SyncTryGet(TestCache & cache, std::wstring const & key, bool expectedSuccess)
    {
        TestCacheEntrySPtr entry;
        bool success = cache.TryGet(key, entry);

        if (success)
        {
            expect(entry) << Common::formatString("TryGet({0}): {1}", key, entry.get()) << fatal;
            expect(entry->GetKey() == key) << Common::formatString("TryGet({0}) = {1}", key, entry->GetKey()) << fatal;
        }
        else
        {
            expect(!entry) << Common::formatString("TryGet({0}): {1}", key, entry.get()) << fatal;
        }

        expect(success == expectedSuccess) << Common::formatString("TryGet({0}, {1}): {2}", key, expectedSuccess, success) << fatal;

        if (expectedSuccess)
        {
            expect(entry.use_count() == 2) << Common::formatString("TryGet({0}) use_count({1}) != 2", key, entry.use_count()) << fatal;
        }
    }
    void LruCacheTest::SyncTryRemove(TestCache & cache, std::wstring const & key, bool expectedSuccess)
    {
        TestCacheEntrySPtr entry;
        bool success = cache.TryGet(key, entry);
        expect(success == expectedSuccess) << Common::formatString("TryGet->Remove({0}, {1}): {2}", key, expectedSuccess, success) << fatal;

        success = cache.TryRemove(key);
        expect(success == expectedSuccess) << Common::formatString("TryRemove({0}, {1}): {2}", key, expectedSuccess, success) << fatal;

        if (expectedSuccess)
        {
            expect(entry.use_count() == 1) << Common::formatString("TryRemove({0}) use_count({1}) != 1", key, entry.use_count()) << fatal;
        }
    }
    void LruCacheTest::SyncAddRemoveHelper(TestCache & cache, int keyCount)
    {
        Trace.WriteInfo(
            TraceComponent, 
            "Add/Remove {0} keys",
            keyCount);

        expect(cache.Size == 0) << Common::formatString("cache size = {0}", cache.Size) << fatal;
        expect(cache.CacheLimit == 0 || cache.EvictionListSize == cache.Size) << Common::formatString("limit = {0} eviction = {1}", cache.CacheLimit, cache.EvictionListSize) << fatal;

        Random rand(static_cast<int>(DateTime::Now().Ticks));

        std::vector<std::wstring> keys;
        for (auto ix=0; ix<keyCount; ++ix)
        {
            keys.push_back(GetRandomKey(rand));
        }

        for (auto ix=0; ix<keyCount; ++ix) 
        {
            SyncTryGet(cache, keys[ix], false);
        }

        Trace.WriteInfo(
            TraceComponent, 
            "Add {0} keys",
            keyCount);

        for (auto ix=0; ix<keyCount; ++ix) 
        {
            SyncTryPut(cache, keys[ix], true);

            expect(cache.Size == ix + 1) << Common::formatString("cache size = {0}", cache.Size) << fatal;
            expect(cache.CacheLimit == 0 || cache.EvictionListSize == cache.Size) << Common::formatString("limit = {0} eviction = {1}", cache.CacheLimit, cache.EvictionListSize) << fatal;

            SyncTryGet(cache, keys[ix], true);
        }

        for (auto ix=0; ix<keyCount; ++ix) 
        {
            SyncTryGet(cache, keys[ix], true);
        }

        Trace.WriteInfo(
            TraceComponent, 
            "Remove {0} keys",
            keyCount);

        for (auto ix=0; ix<keyCount; ++ix) 
        {
            SyncTryRemove(cache, keys[ix], true);

            expect(cache.Size == keyCount - ix - 1) << Common::formatString("cache size = {0}", cache.Size) << fatal;
            expect(cache.CacheLimit == 0 || cache.EvictionListSize == cache.Size) << Common::formatString("limit = {0} eviction = {1}", cache.CacheLimit, cache.EvictionListSize) << fatal;

            SyncTryGet(cache, keys[ix], false);
        }

        for (auto ix=0; ix<keyCount; ++ix) SyncTryGet(cache, keys[ix], false);
        for (auto ix=0; ix<keyCount; ++ix) SyncTryRemove(cache, keys[ix], false);

        expect(cache.Size == 0) << Common::formatString("cache size = {0}", cache.Size) << fatal;
        expect(cache.CacheLimit == 0 || cache.EvictionListSize == cache.Size) << Common::formatString("limit = {0} eviction = {1}", cache.CacheLimit, cache.EvictionListSize) << fatal;
    }
    void LruCacheTest::ClearTestHelper(int keyCount)
    {
        std::size_t cacheLimit = keyCount;
        std::size_t bucketCount = 128;

        auto cacheSPtr = std::make_shared<TestCache>(cacheLimit, bucketCount);

        for (auto ix=0; ix<keyCount; ++ix)
        {
            auto key = wformatString("key{0}", ix);
            SyncTryPut(*cacheSPtr, key, true);
            SyncTryGet(*cacheSPtr, key, true);
        }

        std::vector<std::weak_ptr<TestCacheEntry>> weakPtrs;

        for (auto ix=0; ix<keyCount; ++ix)
        {
            auto key = wformatString("key{0}", ix);

            TestCacheEntrySPtr entry;
            cacheSPtr->TryGet(key, entry);

            std::weak_ptr<TestCacheEntry> weakPtr(entry);

            entry.reset();

            expect(weakPtr.use_count() == 1) << Common::formatString("{0}: wptr use_count {1} != 1", key, weakPtr.use_count()) << fatal;
            expect(weakPtr.lock().get() != nullptr) << Common::formatString("{0}: wptr lock() failed", key) << fatal;
            expect(!weakPtr.expired()) << Common::formatString("{0}: wptr expired {1}", key, weakPtr.expired()) << fatal;
            weakPtr.reset();

            cacheSPtr->TryGet(key, entry);
            weakPtrs.push_back(std::weak_ptr<TestCacheEntry>(entry));
        }

        cacheSPtr.reset();

        for (auto ix=0; ix<keyCount; ++ix)
        {
            auto key = wformatString("key{0}", ix);

            auto & weakPtr = weakPtrs[ix];

            expect(weakPtr.use_count() == 0) << Common::formatString("{0}: wptr use_count {1} != 0", key, weakPtr.use_count()) << fatal;
            expect(weakPtr.lock().get() == nullptr) << Common::formatString("{0}: wptr lock() succeeded", key) << fatal;
            expect(weakPtr.expired()) << Common::formatString("{0}: wptr !expired", key, weakPtr.expired()) << fatal;
        }
    }

    void LruCacheTest::PerfTestHelper(
        int operationCount,
        std::size_t capacity,
        bool enableTrim)
    {
        //SetVerifyOutput localVerifySettings(VerifyOutputSettings::LogOnlyFailures);

        std::size_t bucketCount = 10240;

        LruCache<std::wstring, TestCacheEntry> cache(enableTrim ? capacity : 0, bucketCount);

        Random rand(static_cast<int>(DateTime::Now().Ticks));
        std::vector<TestCacheEntrySPtr> entries;
        for (auto ix=0; ix<operationCount; ++ix)
        {
            entries.push_back(std::make_shared<TestCacheEntry>(GetRandomKey(rand)));
        }

        Stopwatch stopwatch;

        // Write
        
        stopwatch.Restart();
        for (auto it=entries.begin(); it!=entries.end(); ++it)
        {
            auto entry = *it;
            bool success = cache.TryPutOrGet(entry);
            expect(success) << fatal;
        }
        stopwatch.Stop();

        Trace.WriteInfo(
            TraceComponent, 
            "LruCache-put: operations={0} elapsed={1} throughput={2} ops/s", 
            cache.Size, 
            stopwatch.Elapsed,
            (double)cache.Size / stopwatch.ElapsedMilliseconds * 1000);

        // Read

        stopwatch.Restart();
        for (auto it=entries.begin(); it!=entries.end(); ++it)
        {
            std::shared_ptr<TestCacheEntry> result;
            bool success = cache.TryGet((*it)->GetKey(), result);
            expect(success) << fatal;
        }
        stopwatch.Stop();

        Trace.WriteInfo(
            TraceComponent, 
            "LruCache-get: operations={0} elapsed={1} throughput={2} ops/s", 
            cache.Size, 
            stopwatch.Elapsed,
            (double)cache.Size / stopwatch.ElapsedMilliseconds * 1000);

        Trace.WriteInfo(
            TraceComponent, 
            "CacheSize: {0}",
            cache.Size);
    }
}
