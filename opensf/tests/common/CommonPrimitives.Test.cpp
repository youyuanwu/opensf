#include "Common/Bique.h"
#include "Common/BoundedString.h"
#include "Common/ComponentConfig.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/IntrusivePtr.h"
#include "Common/PerformanceCounterData.h"
#include "Common/ProcessUtility.h"
#include "Common/Random.h"
#include "Common/RwLock.h"
#include "Common/ScpFileTransfer.h"
#include "Common/SequenceNumber.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "Common/ThreadpoolWork.h"
#include "Common/ThreadRandom.h"
#include "Common/TimeSpan.h"
#include "Common/Timer.h"
#include "Common/VectorStream.h"
#include "Common/WaitHandle.h"
#include "Transport/TransportConfig.h"
#include "../../threadpool/WorkerPool.h"

import std;
import opensf.common.com;
import boost.ut;

int main()
{
    using namespace boost::ut;
    using namespace Common;
    using namespace std::chrono_literals;

    "FixedUtf16BuffersReserveTheTerminator"_test = []
    {
        wchar_t text[4]{};
        expect(CopyToFixedBuffer(text, L"A\U0001f30d"));
        expect(BoundedString(text, 4) == std::wstring_view(L"A\U0001f30d", 3));
        expect(!BoundedString(text, 3).has_value());

        wchar_t const unterminated[] = {L'a', L'b', L'c', L'd'};
        expect(!CopyToFixedBuffer(text, unterminated));
        expect(BoundedString(text, 4) == std::wstring_view(L"abc", 3));
        expect(!CopyToFixedBuffer(text, nullptr));
        expect(text[0] == L'a');
        expect(CopyToFixedBuffer(text, L""));
        expect(text[0] == L'\0');
    };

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
        WaitForThreadpoolWorkCallbacks(work, false);
        expect(eq(completed.load(), 100));
        SubmitThreadpoolWork(work);
        WaitForThreadpoolWorkCallbacks(work, false);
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
        auto const before = Threadpool::ActiveCallbackCount();
        int during = 0;
        expect(throws<std::runtime_error>([&]
        {
            Threadpool::CallbackScope scope;
            during = Threadpool::ActiveCallbackCount();
            throw std::runtime_error("callback");
        }));
        expect(eq(during, before + 1));
        expect(eq(Threadpool::ActiveCallbackCount(), before));
    };

    "DelayedSubmitUsesTheCustomScheduler"_test = []
    {
        auto pool = Threadpool::CreateCustomPool(1, 1);
        auto first = std::make_shared<std::promise<std::thread::id>>();
        auto worker = first->get_future();
        pool->Submit([first] { first->set_value(std::this_thread::get_id()); });
        expect(worker.wait_for(5s) == std::future_status::ready) << fatal;

        auto delayed = std::make_shared<std::promise<std::thread::id>>();
        auto result = delayed->get_future();
        pool->Submit([delayed] { delayed->set_value(std::this_thread::get_id()); },
            TimeSpan::FromMilliseconds(20), true);
        expect(result.wait_for(5s) == std::future_status::ready) << fatal;
        expect(result.get() == worker.get());
    };

    "QueuedPostRunsOnACountedWorker"_test = []
    {
        auto ran = std::make_shared<std::promise<bool>>();
        auto result = ran->get_future();
        Threadpool::Post([ran, caller = std::this_thread::get_id()]
        {
            ran->set_value(std::this_thread::get_id() != caller && Threadpool::ActiveCallbackCount() > 0);
        });
        expect(result.wait_for(5s) == std::future_status::ready) << fatal;
        expect(result.get());
    };

    "PeriodicDeadlinesAdvanceWhileWorkersAreBusy"_test = []
    {
        auto & pool = opensf::common_worker_pool();
        unsigned const limit = Transport::TransportConfig::GetConfig().ThreadThrottle;
        pool.set_limit(1);
        std::latch started(1);
        std::binary_semaphore release(0);
        pool.post([&]
        {
            started.count_down();
            release.try_acquire_for(5s);
        });
        started.wait();

        auto ticks = std::make_shared<std::atomic<int>>(0);
        auto timer = Timer::Create(TimerTagDefault, [ticks](TimerSPtr const &) { ++*ticks; });
        timer->Change(TimeSpan::Zero, TimeSpan::FromMilliseconds(25));
        std::this_thread::sleep_for(200ms);

        // The saturated pool's FIFO marker observes only ticks queued before release.
        std::promise<int> queued;
        pool.post([&queued, ticks] { queued.set_value(ticks->load()); });
        release.release();
        auto count = queued.get_future().get();
        timer->Cancel();
        pool.set_limit(limit);
        expect(count >= 3);
    };

    "NonconcurrentTimerDropsOverlappingTicks"_test = []
    {
        std::promise<std::chrono::steady_clock::duration> elapsed;
        auto result = elapsed.get_future();
        std::chrono::steady_clock::time_point start;
        unsigned calls = 0;
        auto timer = Timer::Create(TimerTagDefault, [&](TimerSPtr const & self)
        {
            if (++calls == 1)
            {
                start = std::chrono::steady_clock::now();
                // The first tick of the new schedule overlaps this callback.
                self->Change(TimeSpan::Zero, TimeSpan::FromMilliseconds(500));
                std::this_thread::sleep_for(100ms);
            }
            else if (calls == 2)
            {
                elapsed.set_value(std::chrono::steady_clock::now() - start);
            }
        }, false);
        timer->SetCancelWait();
        timer->Change(TimeSpan::Zero);
        auto status = result.wait_for(5s);
        timer->Cancel();
        expect(status == std::future_status::ready) << fatal;
        expect(result.get() >= 450ms);
    };

    "ScpSetupFailureReleasesConcurrentAndSubsequentCallers"_test = []
    {
        auto copy = []
        {
            // A malformed destination fails address resolution before any transfer.
            return ScpFileTransfer::Copy(L"unused", L"invalid host:/unused", L"", L"").IsError(ErrorCodeValue::ObjectClosed);
        };
        std::latch start(4);
        std::atomic<int> closed = 0;
        std::vector<std::thread> callers;
        for (int i = 0; i < 4; ++i)
        {
            callers.emplace_back([&]
            {
                start.arrive_and_wait();
                if (copy()) ++closed;
            });
        }
        for (auto & caller : callers) { caller.join(); }
        expect(closed.load() == 4);
        expect(copy());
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

    "CommandLineQuotesOnlyTheExecutable"_test = []
    {
        expect(ProcessUtility::GetCommandLine(L"my app", L"") == L"\"my app\"");
        expect(ProcessUtility::GetCommandLine(L"\"my app\"", L"--path \"a b\"") == L"\"my app\" --path \"a b\"");
        expect(ProcessUtility::GetCommandLine(L"\"my app", L"-v") == L"\"my app\" -v");
        expect(ProcessUtility::GetCommandLine(L"my app\"", L"") == L"\"my app\"");
    };

    "VectorStreamAllowsZeroLengthReadsAtEnd"_test = []
    {
        std::vector<std::byte> const bytes{std::byte{42}};
        VectorStream reader(bytes);
        std::byte result{};
        reader.ReadBytes(&result, 1);
        reader.ReadBytes(&result, 0);
        expect(result == std::byte{42});
    };

    "BiqueAlignsElementsAndRejectsOversizedBuffers"_test = []
    {
        struct alignas(64) Element { int value; };
        bique<Element> queue(2);
        queue.emplace_back(42);
        expect(reinterpret_cast<std::uintptr_t>(&queue.front()) % alignof(Element) == 0);
        expect(queue.front().value == 42);
        queue.pop_front();

        expect(throws<std::bad_alloc>([] {
            Common::detail::BufferListEntry<Element>::Create(0, std::numeric_limits<size_t>::max());
        }));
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

    "UnseededChoicesRespectBoundsAndDoNotAdvanceReplay"_test = []
    {
        Random replay(42);
        expect(eq(ThreadRandom::Next(0), 0));
        expect(eq(ThreadRandom::Next(1u), 0u));
        for (int i = 0; i < 32; ++i)
        {
            auto const index = ThreadRandom::Next(7);
            auto const fraction = ThreadRandom::NextDouble();
            expect(index >= 0 && index < 7);
            expect(fraction >= 0 && fraction < 1);
        }
        expect(eq(replay.Next(), 1434747710));
    };

    "SeededByteSequencePreservesReplay"_test = []
    {
        Random replay(42);
        expect(replay.NextByte() == 171);
        std::vector<std::byte> bytes(8);
        replay.NextBytes(bytes);
        constexpr std::uint8_t expected[]{35, 32, 133, 42, 66, 184, 130, 44};
        expect(std::ranges::equal(bytes, std::as_bytes(std::span(expected))));
    };

    "ClockConversionsPreserveFileTimeAndRawLeaseTicks"_test = []
    {
        using namespace std::chrono;
        auto const before = system_clock::now();
        auto const now = DateTime::Now();
        auto const after = system_clock::now();
        DateTime const unixEpoch(116444736000000000LL);
        auto const elapsed = (now - unixEpoch).Ticks;
        expect(elapsed >= floor<microseconds>(before.time_since_epoch()).count() * 10);
        expect(elapsed <= floor<microseconds>(after.time_since_epoch()).count() * 10);

        auto const start = Stopwatch::GetTimestamp();
        auto const ticks = Stopwatch::Now().Ticks;
        auto const finish = Stopwatch::GetTimestamp();
        expect(ticks >= start / 100 && ticks <= finish / 100);
        expect(eq(Stopwatch::ConvertTicksToMicroseconds(199), 19));
        expect(eq(Stopwatch::ConvertTicksToMilliseconds(std::int64_t{-19999}), -1));
    };

    "ConcurrentSequenceNumbersAreUniqueAndIncreasing"_test = []
    {
        constexpr size_t workerCount = 4;
        constexpr size_t count = 512;
        std::array<std::int64_t, workerCount * count> values;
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
        static_assert(!std::is_copy_constructible_v<AcquireReadLock>);
        static_assert(!std::is_copy_constructible_v<AcquireWriteLock>);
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

    "LockGuardsReleaseDuringUnwinding"_test = []
    {
        RwLock lock;
        auto fail = [] { throw std::runtime_error("unwind"); };
        expect(throws<std::runtime_error>([&] { AcquireReadLock read(lock); fail(); }));
        expect(throws<std::runtime_error>([&] { AcquireWriteLock write(lock); fail(); }));
        AcquireReadLock read(lock);
    };

    "CloseReleasesEveryAutoResetWaiter"_test = []
    {
        AutoResetEvent event;
        std::latch ready(2);
        auto wait = [&]
        {
            ready.count_down();
            return event.WaitOne(TimeSpan::MaxValue);
        };
        auto first = std::async(std::launch::async, wait);
        auto second = std::async(std::launch::async, wait);
        ready.wait();
        event.Close();
        expect(first.get() && second.get());
        expect(event.WaitOne(0));
    };

    "SwapTransfersPendingAutoResetSignal"_test = []
    {
        AutoResetEvent first(true);
        AutoResetEvent second;
        first.swap(second);
        second.swap(second);
        expect(!first.WaitOne(0));
        expect(second.WaitOne(0));
        expect(!second.WaitOne(0));
    };

    "ConditionWaitReturnsWithCallerLockHeld"_test = []
    {
        Mutex mutex;
        ConditionVariable condition;
        bool ready = false;
        std::thread worker;
        {
            AcquireMutexLock guard(mutex);
            condition.Sleep(guard, TimeSpan::FromMilliseconds(1));
            expect(guard.owns_lock()) << fatal;
            worker = std::thread([&]
            {
                AcquireMutexLock writer(mutex);
                ready = true;
                condition.Wake();
            });
            while (!ready)
            {
                condition.Sleep(guard, TimeSpan::MaxValue);
                expect(guard.owns_lock()) << fatal;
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
