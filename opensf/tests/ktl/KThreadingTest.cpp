#ifdef OPENSF_TEST_SCHED_AFFINITY
#include <cerrno>
#include <sched.h>
#endif

import std;
import boost.ut;
import opensf.ktl.service;

using boost::ut::expect;
using boost::ut::fatal;

void CheckAsyncContextLock();
void CheckAsyncEventWait();
void CheckCloseDuringOpen(ktl::StatusCode openStatus);
void CheckAsyncQueue();
void CheckQueueHandoff();
void CheckOrderedGate();
void CheckQuotaGate();
void CheckDeferredJump();

#ifdef OPENSF_TEST_SCHED_AFFINITY
static std::atomic<unsigned> failPin{0};
static std::atomic<bool> largeMask{false};
static constexpr unsigned highCpu = CPU_SETSIZE + 7;

extern "C" int __real_sched_getaffinity(pid_t, std::size_t, cpu_set_t*);
extern "C" int __wrap_sched_getaffinity(pid_t pid, std::size_t size, cpu_set_t* mask)
{
    if (!largeMask) { return __real_sched_getaffinity(pid, size, mask); }
    if (size < CPU_ALLOC_SIZE(highCpu + 1))
    {
        errno = EINVAL;
        return -1;
    }
    CPU_ZERO_S(size, mask);
    CPU_SET_S(highCpu, size, mask);
    return 0;
}

extern "C" int __real_sched_setaffinity(pid_t, std::size_t, const cpu_set_t*);
extern "C" int __wrap_sched_setaffinity(pid_t pid, std::size_t size, const cpu_set_t* mask)
{
    if (largeMask)
    {
        ktl::Invariant(CPU_ISSET_S(highCpu, size, mask) && CPU_COUNT_S(size, mask) == 1,
            "Worker must be pinned to the single high CPU");
        largeMask = false;
        return 0;
    }
    if (failPin && --failPin == 0)
    {
        errno = EINVAL;
        return -1;
    }
    return __real_sched_setaffinity(pid, size, mask);
}
#endif

static void CheckLocks()
{
    ktl::TrackedMutex lock;
    expect(!lock.owned_by_current_thread()) << fatal;
    {
        std::lock_guard guard(lock);
        expect(lock.owned_by_current_thread()) << fatal;
        expect(!lock.try_lock()) << fatal;
        std::jthread contender([&] {
            ktl::Invariant(!lock.owned_by_current_thread(), "Contender must not own the lock");
            ktl::Invariant(!lock.try_lock(), "Contender must not acquire the held lock");
        });
    }
    expect(!lock.owned_by_current_thread()) << fatal;
    std::unique_lock acquired(lock, std::try_to_lock);
    expect(acquired.owns_lock() && lock.owned_by_current_thread()) << fatal;
}

static void CheckEvents()
{
    using namespace std::chrono;
    KAutoResetEvent single;
    single.SetEvent();
    single.SetEvent();
    auto const expired = steady_clock::now();
    expect(single.WaitUntil(expired)) << fatal;
    expect(!single.WaitUntil(expired)) << fatal;
    expect(!single.WaitUntilSet(0)) << fatal;

    KEvent manual;
    std::latch ready(2);
    auto const deadline = steady_clock::now() + seconds(5);
    auto wait = [&]
    {
        ready.count_down();
        ktl::Invariant(manual.WaitUntil(deadline), "Manual reset event timed out");
    };
    std::thread first(wait);
    std::thread second(wait);
    ready.wait();
    manual.SetEvent();
    first.join();
    second.join();
    expect(manual.WaitUntilSet(0)) << fatal;
    manual.ResetEvent();
    expect(!manual.WaitUntilSet(1)) << fatal;

    KAsyncEvent async(true, true);
    async.ResetEvent();
    expect(!async.IsSignaled()) << fatal;
    async.SetEvent();
    expect(async.IsSignaled()) << fatal;
}

#ifdef OPENSF_TEST_SCHED_AFFINITY
static void CheckWorkerAffinity()
{
    std::vector<cpu_set_t> mask(1);
    while (sched_getaffinity(0, mask.size() * sizeof(cpu_set_t), mask.data()) != 0)
    {
        expect(errno == EINVAL) << fatal;
        mask.resize(mask.size() * 2);
    }
    auto const bytes = mask.size() * sizeof(cpu_set_t);
    auto& system = KtlSystem::GetDefaultKtlSystem();
    auto const available = CPU_COUNT_S(bytes, mask.data());
    expect(system.DefaultThreadPool().GetThreadCount() == (available < 32 ? available : 32)) << fatal;

    int first = -1, last = -1;
    for (int cpu = 0; cpu < mask.size() * CPU_SETSIZE; ++cpu)
    {
        if (!CPU_ISSET_S(cpu, bytes, mask.data())) { continue; }
        if (first < 0) { first = cpu; }
        last = cpu;
    }
    expect(first >= 0) << fatal;
    CPU_ZERO_S(bytes, mask.data());
    CPU_SET_S(first, bytes, mask.data());
    CPU_SET_S(last, bytes, mask.data());
    expect(sched_setaffinity(0, bytes, mask.data()) == 0) << fatal;

    struct Probe : KThreadPool::WorkItem
    {
        std::vector<cpu_set_t> affinity;
        std::latch* ready;
        int cpu = -1;

        void Execute() override
        {
            auto const bytes = affinity.size() * sizeof(cpu_set_t);
            ktl::Invariant(sched_getaffinity(0, bytes, affinity.data()) == 0, "Failed to read worker affinity");
            ktl::Invariant(CPU_COUNT_S(bytes, affinity.data()) == 1, "Worker must be pinned to one CPU");
            cpu = sched_getcpu();
            // Hold this worker until every worker has sampled its own affinity.
            ready->arrive_and_wait();
        }
    };

    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    // Fail the second worker when possible. Creation must join any worker already waiting for work.
    KThreadPool::SPtr failed;
    failPin = first == last ? 1 : 2;
    expect(KThreadPool::Create(failed, allocator, KTL_TAG_TEST, 2) == ktl::status::unsuccessful) << fatal;
    expect(!failed && failPin == 0) << fatal;

    // A single allowed CPU can be beyond the end of a fixed-size cpu_set_t.
    largeMask = true;
    KThreadPool::SPtr sparse;
    expect(ktl::status::succeeded(KThreadPool::Create(sparse, allocator, KTL_TAG_TEST, 1))) << fatal;
    expect(!largeMask && sparse->GetThreadCount() == 1) << fatal;
    sparse->Wait();

    for (std::uint32_t limit : {0u, 1u})
    {
        KThreadPool::SPtr pool;
        expect(ktl::status::succeeded(KThreadPool::Create(pool, allocator, KTL_TAG_TEST, limit))) << fatal;
        std::uint32_t count = (limit || first == last) ? 1 : 2;
        expect(pool->GetThreadCount() == count) << fatal;
        std::latch ready(count);
        Probe probes[2];
        for (std::uint32_t i = 0; i < count; ++i)
        {
            probes[i].affinity.resize(mask.size());
            probes[i].ready = &ready;
            pool->QueueWorkItem(probes[i]);
        }
        ready.wait();
        pool->Wait();
        if (count == 1) { expect(probes[0].cpu == first) << fatal; }
        else
        {
            expect((probes[0].cpu == first && probes[1].cpu == last) ||
                   (probes[1].cpu == first && probes[0].cpu == last)) << fatal;
        }
    }
}

#endif

static void CheckQueueDrain()
{
    KThreadPool::SPtr pool;
    expect(ktl::status::succeeded(KThreadPool::Create(pool, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 1))) << fatal;
    void* registration = nullptr;
    auto callback = [](void*, ktl::IoRequest*, std::uint32_t, std::uint32_t) {
        ktl::Invariant(false, "Unexpected I/O callback");
    };
    expect(pool->RegisterIoCompletionCallback(nullptr, callback, nullptr, &registration) == ktl::status::not_supported) << fatal;
    expect(!registration) << fatal;

    struct Batch : KThreadPool::WorkItem
    {
        KThreadPool* pool;
        KAutoResetEvent submitted;
        int completed = 0;
        KThreadPool::ParameterizedWorkItem<int&> global{completed, [](int& n) { ktl::Invariant(n == 1, "n == 1"); ++n; }};
        KThreadPool::ParameterizedWorkItem<int&> local{completed, [](int& n) { ktl::Invariant(n == 0, "n == 0"); ++n; }};

        void Execute() override
        {
            pool->QueueWorkItem(global);
            pool->QueueWorkItem(local, true);
            submitted.SetEvent();
        }
    } batch;
    batch.pool = pool.RawPtr();
    pool->QueueWorkItem(batch);
    expect(batch.submitted.WaitUntilSet(5000)) << fatal;
    std::jthread concurrentWait([&] { pool->Wait(); });
    pool->Wait();
    concurrentWait.join();
    pool->Wait();
    expect(batch.completed == 2) << fatal;
}

static void CheckDeferredClose(ktl::StatusCode closeStatus)
{
    struct Service final : KAsyncServiceBase
    {
        using KAsyncServiceBase::StartOpen;
        using KAsyncServiceBase::StartClose;
        using KAsyncServiceBase::TryAcquireServiceActivity;
        using KAsyncServiceBase::ReleaseServiceActivity;

        KEvent closing;
        std::atomic<unsigned> closes{0};
        ktl::StatusCode result;

        void OnServiceOpen() override
        {
            SetDeferredCloseBehavior();
            CompleteOpen(ktl::status::success);
        }

        void OnDeferredClosing() override { closing.SetEvent(); }
        void OnServiceClose() override
        {
            ++closes;
            CompleteClose(result);
        }
    };

    KSharedPtr<Service> service = new (KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator()) Service();
    service->result = closeStatus;
    KServiceSynchronizer opened, closed;
    expect(service->StartOpen(nullptr, opened.OpenCompletionCallback()) == ktl::status::pending) << fatal;
    expect(opened.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(service->TryAcquireServiceActivity() && service->TryAcquireServiceActivity()) << fatal;
    expect(service->StartClose(nullptr, closed.CloseCompletionCallback()) == ktl::status::pending) << fatal;
    expect(service->closing.WaitUntilSet(5000)) << fatal;
    expect(!service->TryAcquireServiceActivity()) << fatal;
    expect(!service->ReleaseServiceActivity() && service->closes == 0) << fatal;
    bool completed = true;
    expect(closed.WaitForCompletion(0, &completed) == ktl::status::io_timeout && !completed) << fatal;
    expect(service->ReleaseServiceActivity()) << fatal;
    expect(closed.WaitForCompletion(5000, &completed) == closeStatus && completed && service->closes == 1) << fatal;
}

static ktl::Awaitable<bool> CheckContinuation(KtlSystem& system)
{
    co_await ktl::CorHelper::ThreadPoolThread(system.DefaultThreadPool());
    bool owned = system.IsCurrentThreadOwned();
    bool scheduled = co_await ktl::CorHelper::ContinueOnNonKtlThread(system);
    co_return owned && scheduled && !system.IsCurrentThreadOwned();
}

static void CheckWaiterLists()
{
    struct Waiter
    {
        virtual ~Waiter() = default;
        KListEntry pending;
        KListEntry ready;
    } first, second;
    KNodeList<Waiter> pending, ready;
    expect(!pending.Remove(&first) && !pending.IsOnList(&first)) << fatal;
    pending.AppendTail(&first, &Waiter::pending);
    pending.AppendTail(&second, &Waiter::pending);
    ready.AppendTail(&second, &Waiter::ready);
    KNodeList<Waiter> queue;
    queue.AppendTail(pending);
    auto waiters = std::move(queue);
    expect(pending.IsEmpty() && queue.IsEmpty() && waiters.RemoveHead() == &first) << fatal;
    expect(waiters.Remove(&second) == &second && waiters.IsEmpty()) << fatal;
    expect(ready.RemoveHead() == &second) << fatal;
}

static void CheckLockHandoff(KtlSystem& system)
{
    ktl::KCoLock lock(system);
    ktl::SyncAwait(lock.AcquireAsync());
    auto first = lock.AcquireAsync();
    auto second = lock.AcquireAsync();
    expect(lock.Release()) << fatal;
    ktl::SyncAwait(first);
    expect(!second.IsReady()) << fatal;
    expect(lock.Release()) << fatal;
    ktl::SyncAwait(second);
    expect(lock.Release()) << fatal;
}

namespace
{
    const boost::ut::suite<"KThreading"> tests = []
    {
        using boost::ut::operator""_test;
        "KThreading/Locks"_test = [] { CheckLocks(); };
        "KThreading/Events"_test = [] { CheckEvents(); };
        "KThreading/AsyncEventWait"_test = [] { CheckAsyncEventWait(); };
        "KThreading/WaiterLists"_test = [] { CheckWaiterLists(); };
#ifdef OPENSF_TEST_SCHED_AFFINITY
        "KThreading/WorkerAffinity"_test = [] { std::thread(CheckWorkerAffinity).join(); };
#endif
        "KThreading/QueueDrain"_test = [] { CheckQueueDrain(); };
        "KThreading/AsyncQueue"_test = [] { CheckAsyncQueue(); };
        "KThreading/QueueHandoff"_test = [] { CheckQueueHandoff(); };
        "KThreading/OrderedGate"_test = [] { CheckOrderedGate(); };
        "KThreading/QuotaGate"_test = [] { CheckQuotaGate(); };
        "KThreading/DeferredJump"_test = [] { CheckDeferredJump(); };
        "KThreading/DeferredClose"_test = [] { CheckDeferredClose(ktl::status::success); };
        "KThreading/DeferredCloseTimeout"_test = [] { CheckDeferredClose(ktl::status::io_timeout); };
        "KThreading/CloseDuringOpen"_test = [] { CheckCloseDuringOpen(ktl::status::success); };
        "KThreading/CloseDuringFailedOpen"_test = [] { CheckCloseDuringOpen(ktl::status::cancelled); };
        "KThreading/LockHandoff"_test = [] { CheckLockHandoff(KtlSystem::GetDefaultKtlSystem()); };
        "KThreading/AsyncContextLock"_test = [] { CheckAsyncContextLock(); };
        "KThreading/Continuation"_test = [] { expect(ktl::SyncAwait(CheckContinuation(KtlSystem::GetDefaultKtlSystem()))); };
    };
}
