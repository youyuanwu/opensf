#include <cerrno>
#include <chrono>
#include <latch>
#include <sched.h>
#include <thread>
#include <unistd.h>
#include <vector>
#include <ktl.h>

static void CheckLocks()
{
    static KGlobalSpinLockStorage global;
    auto& lock = global.Lock();
    KInvariant(!lock.IsOwned());
    KInvariant(lock.TryAcquire());
    KInvariant(lock.IsOwned());

    KReaderWriterSpinLock readers;
    readers.AcquireShared();
    std::thread contender([&]
    {
        KInvariant(!lock.IsOwned());
        KInvariant(!lock.TryAcquire());
        KInvariant(!readers.TryAcquireExclusive());
        KInvariant(readers.TryAcquireShared());
        readers.ReleaseShared();
    });
    contender.join();
    readers.ReleaseShared();
    lock.Release();
    KInvariant(!lock.IsOwned());
    KInvariant(readers.TryAcquireExclusive());
    readers.ReleaseExclusive();
}

static void CheckEvents()
{
    using namespace std::chrono;
    KAutoResetEvent single;
    single.SetEvent();
    single.SetEvent();
    auto const expired = steady_clock::now();
    KInvariant(single.WaitUntil(expired));
    KInvariant(!single.WaitUntil(expired));
    KInvariant(!single.WaitUntilSet(0));

    KEvent manual;
    std::latch ready(2);
    auto const deadline = steady_clock::now() + seconds(5);
    auto wait = [&]
    {
        ready.count_down();
        KInvariant(manual.WaitUntil(deadline));
    };
    std::thread first(wait);
    std::thread second(wait);
    ready.wait();
    manual.SetEvent();
    first.join();
    second.join();
    KInvariant(manual.WaitUntilSet(0));
    manual.ResetEvent();
    KInvariant(!manual.WaitUntilSet(1));

    KAsyncEvent async(TRUE, TRUE);
    async.ResetEvent();
    KInvariant(!async.IsSignaled());
    async.SetEvent();
    KInvariant(async.IsSignaled());
}

static void CheckThreadLifetime()
{
    KThread::SPtr thread;
    auto run = [](void* context)
    {
        KInvariant(KThread::GetCurrentThreadId() == static_cast<KThread::Id>(::gettid()));
        ++*static_cast<int*>(context);
    };
    int completed = 0;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KInvariant(NT_SUCCESS(KThread::Create(run, &completed, thread, allocator)));
    thread->Wait();
    thread->Wait();
    KInvariant(completed == 1);
    KInvariant(NT_SUCCESS(KThread::Create(run, &completed, thread, allocator)));
    thread.Reset();
    KInvariant(completed == 2);
}

static void CheckWorkerAffinity()
{
    std::vector<cpu_set_t> mask(1);
    while (sched_getaffinity(0, mask.size() * sizeof(cpu_set_t), mask.data()) != 0)
    {
        KInvariant(errno == EINVAL);
        mask.resize(mask.size() * 2);
    }
    auto const bytes = mask.size() * sizeof(cpu_set_t);
    auto& system = KtlSystem::GetDefaultKtlSystem();
    auto const available = CPU_COUNT_S(bytes, mask.data());
    KInvariant(system.DefaultThreadPool().GetThreadCount() == (available < 32 ? available : 32));

    int first = -1, last = -1;
    for (int cpu = 0; cpu < mask.size() * CPU_SETSIZE; ++cpu)
    {
        if (!CPU_ISSET_S(cpu, bytes, mask.data())) { continue; }
        if (first < 0) { first = cpu; }
        last = cpu;
    }
    KInvariant(first >= 0);
    CPU_ZERO_S(bytes, mask.data());
    CPU_SET_S(first, bytes, mask.data());
    CPU_SET_S(last, bytes, mask.data());
    KInvariant(sched_setaffinity(0, bytes, mask.data()) == 0);

    struct Probe : KThreadPool::WorkItem
    {
        std::vector<cpu_set_t> affinity;
        std::latch* ready;
        int cpu = -1;

        void Execute() override
        {
            auto const bytes = affinity.size() * sizeof(cpu_set_t);
            KInvariant(sched_getaffinity(0, bytes, affinity.data()) == 0);
            KInvariant(CPU_COUNT_S(bytes, affinity.data()) == 1);
            cpu = sched_getcpu();
            // Hold this worker until every worker has sampled its own affinity.
            ready->arrive_and_wait();
        }
    };

    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    for (ULONG limit : {0u, 1u})
    {
        KThreadPool::SPtr pool;
        KInvariant(NT_SUCCESS(KThreadPool::Create(pool, allocator, KTL_TAG_TEST, limit)));
        ULONG count = (limit || first == last) ? 1 : 2;
        KInvariant(pool->GetThreadCount() == count);
        std::latch ready(count);
        Probe probes[2];
        for (ULONG i = 0; i < count; ++i)
        {
            probes[i].affinity.resize(mask.size());
            probes[i].ready = &ready;
            pool->QueueWorkItem(probes[i]);
        }
        ready.wait();
        pool->Wait();
        if (count == 1) { KInvariant(probes[0].cpu == first); }
        else
        {
            KInvariant((probes[0].cpu == first && probes[1].cpu == last) ||
                       (probes[1].cpu == first && probes[0].cpu == last));
        }
    }
}

static void CheckQueueDrain()
{
    KThreadPool::SPtr pool;
    KInvariant(NT_SUCCESS(KThreadPool::Create(pool, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 1)));

    struct Batch : KThreadPool::WorkItem
    {
        KThreadPool* pool;
        KAutoResetEvent submitted;
        int completed = 0;
        KThreadPool::ParameterizedWorkItem<int&> global{completed, [](int& n) { KInvariant(n == 1); ++n; }};
        KThreadPool::ParameterizedWorkItem<int&> local{completed, [](int& n) { KInvariant(n == 0); ++n; }};

        void Execute() override
        {
            pool->QueueWorkItem(global);
            pool->QueueWorkItem(local, TRUE);
            submitted.SetEvent();
        }
    } batch;
    batch.pool = pool.RawPtr();
    pool->QueueWorkItem(batch);
    KInvariant(batch.submitted.WaitUntilSet(5000));
    pool->Wait();
    pool->Wait();
    KInvariant(batch.completed == 2);
}

static void CheckDeferredClose()
{
    struct Service final : KAsyncServiceBase
    {
        using KAsyncServiceBase::StartOpen;
        using KAsyncServiceBase::StartClose;
        using KAsyncServiceBase::TryAcquireServiceActivity;
        using KAsyncServiceBase::ReleaseServiceActivity;

        KEvent closing;
        std::atomic<unsigned> closes{0};

        void OnServiceOpen() override
        {
            SetDeferredCloseBehavior();
            CompleteOpen(STATUS_SUCCESS);
        }

        void OnDeferredClosing() override { closing.SetEvent(); }
        void OnServiceClose() override
        {
            ++closes;
            CompleteClose(STATUS_SUCCESS);
        }
    };

    KSharedPtr<Service> service = _new(KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator()) Service();
    KServiceSynchronizer opened, closed;
    KInvariant(service->StartOpen(nullptr, opened.OpenCompletionCallback()) == STATUS_PENDING);
    KInvariant(opened.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(service->TryAcquireServiceActivity() && service->TryAcquireServiceActivity());
    KInvariant(service->StartClose(nullptr, closed.CloseCompletionCallback()) == STATUS_PENDING);
    KInvariant(service->closing.WaitUntilSet(5000));
    KInvariant(!service->TryAcquireServiceActivity());
    KInvariant(!service->ReleaseServiceActivity() && service->closes == 0);
    KInvariant(service->ReleaseServiceActivity());
    KInvariant(closed.WaitForCompletion(5000) == STATUS_SUCCESS && service->closes == 1);
}

static ktl::Awaitable<void> CheckContinuation(KtlSystem& system)
{
    co_await ktl::CorHelper::ThreadPoolThread(system.DefaultThreadPool());
    KInvariant(system.IsCurrentThreadOwned());
    bool scheduled = co_await ktl::CorHelper::ContinueOnNonKtlThread(system);
    KInvariant(scheduled && !system.IsCurrentThreadOwned());
}

static void CheckLockHandoff(KtlSystem& system)
{
    ktl::KCoLock lock(system);
    ktl::SyncAwait(lock.AcquireAsync());
    auto first = lock.AcquireAsync();
    auto second = lock.AcquireAsync();
    KInvariant(lock.Release());
    ktl::SyncAwait(first);
    KInvariant(!second.IsReady());
    KInvariant(lock.Release());
    ktl::SyncAwait(second);
    KInvariant(lock.Release());
}

int main()
{
    if (!NT_SUCCESS(KtlSystem::Initialize())) { return 1; }
    CheckLocks();
    CheckEvents();
    CheckThreadLifetime();
    // Change only the affinity of a temporary pool creator.
    std::thread(CheckWorkerAffinity).join();
    CheckQueueDrain();
    CheckDeferredClose();
    auto& system = KtlSystem::GetDefaultKtlSystem();
    CheckLockHandoff(system);
    ktl::SyncAwait(CheckContinuation(system));
    KtlSystem::Shutdown();
    return 0;
}
