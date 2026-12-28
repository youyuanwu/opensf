#include <thread>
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

static void CheckEventsAndPermits()
{
    KAutoResetEvent single;
    single.SetEvent();
    single.SetEvent();
    KInvariant(single.WaitUntilSet(0));
    KInvariant(!single.WaitUntilSet(0));

    KEvent manual;
    KSemaphore permits(0, 2);
    KSemaphore invalid(2, 1);
    KInvariant(invalid.Status() == STATUS_INVALID_PARAMETER);
    auto wait = [&]
    {
        permits.Subtract();
        KInvariant(manual.WaitUntilSet(5000));
    };
    std::thread first(wait);
    std::thread second(wait);
    permits.Add(2);
    manual.SetEvent();
    first.join();
    second.join();
    KInvariant(manual.WaitUntilSet(0));
    manual.ResetEvent();
    KInvariant(!manual.WaitUntilSet(1));
}

static void CheckThreadLifetime()
{
    KThread::SPtr thread;
    auto run = [](void* context) { ++*static_cast<int*>(context); };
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
    CheckEventsAndPermits();
    CheckThreadLifetime();
    auto& system = KtlSystem::GetDefaultKtlSystem();
    CheckLockHandoff(system);
    ktl::SyncAwait(CheckContinuation(system));
    KtlSystem::Shutdown();
    return 0;
}
