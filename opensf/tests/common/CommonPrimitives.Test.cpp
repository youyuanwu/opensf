#include <windows.h>
#include <winbase.h>
#include "Common/Bique.h"
#include "Common/ComUnknownBase.h"
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/IntrusivePtr.h"
#include "Common/PerformanceCounterData.h"
#include "Common/RwLock.h"
#include "Common/SequenceNumber.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "../../threadpool/WorkerPool.h"

import boost.ut;

int main()
{
    using namespace boost::ut;
    using namespace Common;
    using namespace std::chrono_literals;

    "BlockedWorkerCanWaitForAQueuedCompletion"_test = []
    {
        std::binary_semaphore done(0);
        std::promise<bool> completed;
        opensf::worker_pool pool(2, 1);
        pool.post([&]
        {
            pool.post([&] { done.release(); });
            completed.set_value(done.try_acquire_for(5s));
        });
        expect(completed.get_future().get()) << fatal;
    };

    "ThreadLimitChangesUnblockQueuedWork"_test = []
    {
        std::binary_semaphore release(0);
        std::promise<void> started;
        auto second = started.get_future();
        opensf::worker_pool pool(1, 2);
        pool.post([&] { release.try_acquire_for(5s); });
        pool.post([&] { started.set_value(); });
        expect(second.wait_for(200ms) == std::future_status::timeout);
        pool.set_limit(2);
        expect(second.wait_for(3s) == std::future_status::ready);
        release.release();
    };

    "PoolShutdownDrainsQueuedWork"_test = []
    {
        std::atomic<int> completed = 0;
        {
            opensf::worker_pool pool(2);
            for (int i = 0; i < 100; ++i) { pool.post([&] { ++completed; }); }
        }
        expect(eq(completed.load(), 100));
    };

    "WorkHandleCanBeResubmittedAndDrained"_test = []
    {
        std::atomic<int> completed = 0;
        auto work = CreateThreadpoolWork([](PTP_CALLBACK_INSTANCE, void * state, PTP_WORK)
        {
            ++*static_cast<std::atomic<int> *>(state);
        }, &completed, nullptr);
        for (int i = 0; i < 100; ++i) { SubmitThreadpoolWork(work); }
        WaitForThreadpoolWorkCallbacks(work, FALSE);
        expect(eq(completed.load(), 100));
        SubmitThreadpoolWork(work);
        WaitForThreadpoolWorkCallbacks(work, FALSE);
        CloseThreadpoolWork(work);
        expect(eq(completed.load(), 101));
    };

    "InlinePostDoesNotCountAnotherWorker"_test = []
    {
        auto const caller = std::this_thread::get_id();
        auto const before = Threadpool::ActiveCallbackCount();
        bool ranInline = false;
        Threadpool::Post([&]
        {
            ranInline = caller == std::this_thread::get_id() && Threadpool::ActiveCallbackCount() == before;
        }, TimeSpan::Zero, true);
        expect(ranInline);
    };

    "CallbackCountIsRestoredOnUnwind"_test = []
    {
        struct Work
        {
            static void Callback(PTP_CALLBACK_INSTANCE, PVOID state, PTP_WORK)
            {
                *static_cast<LONG *>(state) = Threadpool::ActiveCallbackCount();
                throw std::runtime_error("callback");
            }
        };

        LONG const before = Threadpool::ActiveCallbackCount();
        LONG during = 0;
        expect(throws<std::runtime_error>([&] { Threadpool::WorkCallback<Work>(nullptr, &during, nullptr); }));
        expect(eq(during, before + 1));
        expect(eq(Threadpool::ActiveCallbackCount(), before));
    };

    "ConcurrentPerformanceUpdatesUseRegisteredStorage"_test = []
    {
        PerformanceCounterData counter{0};
        std::atomic_ref registered(counter.RawValue);
        std::latch start(2);
        std::thread worker([&]
        {
            start.arrive_and_wait();
            for (int i = 0; i < 1000; ++i) { counter.IncrementBy(2); }
        });
        start.arrive_and_wait();
        for (int i = 0; i < 1000; ++i) { registered.fetch_add(1); }
        worker.join();
        expect(eq(counter.set_Value(-1), 3000));
        expect(eq(registered.load(), -1));
    };

    "BiqueRetainsOnlyUnsharedBuffersForReuse"_test = []
    {
        struct Buffer : Common::detail::BufferData
        {
            void OnDestroy() override { ++destroyed; }
            int destroyed = 0;
        } buffer;

        buffer.AddRef();
        buffer.Release();
        expect(!buffer.ReleaseIfShared()) << fatal;
        expect(eq(buffer.destroyed, 0));

        buffer.AddRef();
        expect(buffer.ReleaseIfShared()) << fatal;
        expect(eq(buffer.destroyed, 0));
        buffer.Release();
        expect(eq(buffer.destroyed, 1));
    };

    "ConcurrentSequenceNumbersAreUniqueAndIncreasing"_test = []
    {
        constexpr size_t workerCount = 4;
        constexpr size_t count = 512;
        std::array<int64, workerCount * count> values;
        std::latch start(workerCount);
        std::array<std::thread, workerCount> workers;
        for (size_t i = 0; i < workers.size(); ++i)
        {
            workers[i] = std::thread([&, i]
            {
                start.arrive_and_wait();
                std::generate_n(values.begin() + i * count, count, SequenceNumber::GetNext);
            });
        }
        for (auto & worker : workers) { worker.join(); }
        for (size_t i = 0; i < values.size(); i += count)
        {
            expect(std::is_sorted(values.begin() + i, values.begin() + i + count)) << fatal;
        }
        std::sort(values.begin(), values.end());
        expect(std::adjacent_find(values.begin(), values.end()) == values.end()) << fatal;
    };

    "ConcurrentErrorsKeepTheFirstFailure"_test = []
    {
        FirstErrorTracker tracker;
        std::latch start(2);
        auto update = [&](ErrorCodeValue::Enum error)
        {
            start.arrive_and_wait();
            tracker.Update(error);
            return tracker.ReadValue();
        };
        ErrorCodeValue::Enum observed;
        std::thread worker([&] { observed = update(ErrorCodeValue::Timeout); });
        auto const first = update(ErrorCodeValue::StaleRequest);
        worker.join();
        expect(first == ErrorCodeValue::Timeout || first == ErrorCodeValue::StaleRequest) << fatal;
        expect(observed == first) << fatal;
        tracker.Update(ErrorCodeValue::ObjectClosed);
        expect(tracker.ReadValue() == first) << fatal;
    };

    "GlobalForwardsArgumentsAndPreservesBorrowedPointers"_test = []
    {
        struct Item
        {
            Item(std::unique_ptr<int> value, int & destination)
            {
                destination = *value;
            }
        };

        int result = 0;
        auto global = make_global<Item>(std::make_unique<int>(42), result);
        auto const alias = global;
        auto borrowed = global.get();
        global = {};
        expect(eq(result, 42)) << fatal;
        expect(alias.get() == borrowed) << fatal;
        expect(&*alias == borrowed) << fatal;
    };

    "ConcurrentReadersAndExclusiveWriters"_test = []
    {
        RwLock lock;
        std::latch readers(2);
        int value = 0;
        auto update = [&]
        {
            {
                AcquireReadLock read(lock);
                readers.arrive_and_wait();
            }
            for (int i = 0; i < 1000; ++i)
            {
                AcquireWriteLock write(lock);
                ++value;
            }
        };
        std::thread first(update);
        std::thread second(update);
        first.join();
        second.join();
        expect(eq(value, 2000)) << fatal;
    };

    "ConditionWaitReturnsWithCallerLockHeld"_test = []
    {
        Mutex mutex;
        ConditionVariable condition(mutex);
        bool ready = false;
        std::thread worker;
        {
            AcquireMutexLock guard(&mutex);
            condition.Sleep(TimeSpan::FromMilliseconds(1));
            worker = std::thread([&]
            {
                AcquireMutexLock writer(&mutex);
                ready = true;
                condition.Wake();
            });
            while (!ready)
            {
                condition.Sleep(TimeSpan::MaxValue);
            }
        }
        worker.join();
        expect(ready) << fatal;
    };

    "TryAddRefCannotResurrectAReleasedObject"_test = []
    {
        struct Object : ComUnknownBase
        {
            explicit Object(ULONG & result) : result_(result) {}
            ~Object() override { result_ = BaseTryAddRef(); }
            using ComUnknownBase::BaseRelease;
            using ComUnknownBase::BaseTryAddRef;
            ULONG & result_;
        };

        ULONG finalAttempt = 1;
        auto object = new Object(finalAttempt);
        expect(eq(object->BaseTryAddRef(), 2u)) << fatal;
        expect(eq(object->BaseRelease(), 1u)) << fatal;
        expect(eq(object->BaseRelease(), 0u)) << fatal;
        expect(eq(finalAttempt, 0u)) << fatal;
    };

    "IntrusiveBulkReferencesSurviveConcurrentCopies"_test = []
    {
        struct Object : basic_ref_counted
        {
            explicit Object(bool & destroyed) : destroyed_(destroyed) {}
            ~Object() override { destroyed_ = true; }
            bool & destroyed_;
        };

        bool destroyed = false;
        auto owner = make_intrusive<Object>(destroyed);
        owner->NonInterlockedAddRef(1);
        intrusive_ptr<Object> reserved(owner.get(), false);
        std::thread worker([&]
        {
            for (int i = 0; i < 1000; ++i) { auto copy = reserved; }
        });
        owner.reset();
        worker.join();
        expect(!destroyed) << fatal;
        reserved.reset();
        expect(destroyed) << fatal;
    };
}
