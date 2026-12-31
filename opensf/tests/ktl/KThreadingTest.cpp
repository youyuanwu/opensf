#include <cerrno>
#include <latch>
#include <sched.h>
#include <sys/socket.h>
#include <unistd.h>
#include <ktl.h>
#include <kawipc.h>
#include <KtlTrackedMutex.h>

import std;

static std::atomic<unsigned> failPin{0};
static std::atomic<bool> largeMask{false};
static constexpr unsigned highCpu = CPU_SETSIZE + 7;

static std::atomic<unsigned> acceptFailures{0};
static std::counting_semaphore<> failedAccepts{0};

extern "C" int __real_accept4(int, sockaddr*, socklen_t*, int);
extern "C" int __wrap_accept4(int fd, sockaddr* address, socklen_t* size, int flags)
{
    if (acceptFailures)
    {
        auto remaining = --acceptFailures;
        failedAccepts.release();
        errno = remaining ? ENOBUFS : EMFILE;
        return -1;
    }
    return __real_accept4(fd, address, size, flags);
}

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
        KInvariant(CPU_ISSET_S(highCpu, size, mask) && CPU_COUNT_S(size, mask) == 1);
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

static void CheckLocks()
{
    ktl::TrackedMutex lock;
    KInvariant(!lock.owned_by_current_thread());
    K_LOCK_BLOCK(lock)
    {
        KInvariant(lock.owned_by_current_thread());
        KInvariant(!lock.try_lock());
        std::jthread contender([&] {
            KInvariant(!lock.owned_by_current_thread());
            KInvariant(!lock.try_lock());
        });
        break;
    }
    KInvariant(!lock.owned_by_current_thread());
    std::unique_lock acquired(lock, std::try_to_lock);
    KInvariant(acquired.owns_lock() && lock.owned_by_current_thread());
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

    KAsyncEvent async(true, true);
    async.ResetEvent();
    KInvariant(!async.IsSignaled());
    async.SetEvent();
    KInvariant(async.IsSignaled());
}

static void CheckIpcEvents()
{
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    EVENTHANDLEFD event;
    KInvariant(KAWIpcEventWaiter::CreateEventWaiter(nullptr, event) == STATUS_SUCCESS);
    KFinally([&] { KInvariant(KAWIpcEventWaiter::CleanupEventWaiter(event) == STATUS_SUCCESS); });
    KAWIpcEventWaiter::SPtr waiter;
    KAWIpcEventKicker::SPtr kicker;
    KInvariant(KAWIpcEventWaiter::Create(allocator, KTL_TAG_TEST, waiter) == STATUS_SUCCESS);
    KInvariant(KAWIpcEventKicker::Create(allocator, KTL_TAG_TEST, event, kicker) == STATUS_SUCCESS);

    KSynchronizer pending;
    waiter->StartWait(event, nullptr, pending);
    KInvariant(pending.WaitForCompletion(20) == STATUS_IO_TIMEOUT);
    KInvariant(waiter->Cancel());
    KInvariant(pending.WaitForCompletion(1000) == STATUS_CANCELLED);

    KInvariant(kicker->Kick() == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(waiter->WaitAsync(event, nullptr)) == STATUS_SUCCESS);
    waiter->Reuse();
    KSynchronizer signaled;
    waiter->StartWait(event, nullptr, signaled);
    KInvariant(kicker->Kick() == STATUS_SUCCESS);
    KInvariant(signaled.WaitForCompletion(1000) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(waiter->WaitAsync(opensf::os::ipc_event::invalid_handle, nullptr)) == STATUS_INVALID_HANDLE);
}

static void CheckIpcPipes()
{
    struct Server final : KAWIpcServer
    {
        KAWIpcServerPipe::SPtr peer;
        KAutoResetEvent accepted;

        ktl::Awaitable<ktl::StatusCode> OnIncomingConnection(
            KAWIpcServerPipe& pipe, KAWIpcServerClientConnection::SPtr& connection) override
        {
            auto status = co_await KAWIpcServer::OnIncomingConnection(pipe, connection);
            if (status == STATUS_SUCCESS)
            {
                peer = &pipe;
                accepted.SetEvent();
            }
            co_return status;
        }
    };

    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    auto address = (std::uint64_t{0x4b544c} << 32) | static_cast<unsigned>(getpid());
    KSharedPtr<Server> server = _new(KTL_TAG_TEST, allocator) Server();
    acceptFailures = 2;
    KInvariant(ktl::SyncAwait(server->OpenAsync(address)) == STATUS_SUCCESS);
    KAWIpcClient::SPtr client;
    KInvariant(KAWIpcClient::Create(allocator, KTL_TAG_TEST, client) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(client->OpenAsync()) == STATUS_SUCCESS);
    KAWIpcClientServerConnection::SPtr connection;
    KInvariant(client->CreateClientServerConnection(connection) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(client->ConnectPipe(address, *connection)) == STATUS_SUCCESS);
    KInvariant(server->accepted.WaitUntilSet(5000));
    KInvariant(failedAccepts.try_acquire() && failedAccepts.try_acquire());
    auto pipe = connection->GetClientPipe();

    KBuffer::SPtr out, in;
    KInvariant(KBuffer::Create(sizeof(int), out, allocator) == STATUS_SUCCESS);
    KInvariant(KBuffer::Create(sizeof(int), in, allocator) == STATUS_SUCCESS);
    std::uint32_t sent = 0, received = 0;
    auto read = server->peer->ReceiveDataAsync(false, *in, received);
    *static_cast<int*>(out->GetBuffer()) = 42;
    KInvariant(ktl::SyncAwait(pipe->SendDataAsync(false, *out, sent)) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(read) == STATUS_SUCCESS && sent == sizeof(int) && received == sent);
    KInvariant(*static_cast<int*>(in->GetBuffer()) == 42);

    // Descriptor-only packets have zero payload bytes but deliver a usable duplicate.
    EVENTHANDLEFD event;
    KInvariant(KAWIpcEventWaiter::CreateEventWaiter(nullptr, event) == STATUS_SUCCESS);
    *static_cast<int*>(out->GetBuffer()) = event.Get();
    KInvariant(ktl::SyncAwait(server->peer->SendDataAsync(true, *out, sent)) == STATUS_SUCCESS && !sent);
    KInvariant(ktl::SyncAwait(pipe->ReceiveDataAsync(true, *in, received)) == STATUS_SUCCESS && !received);
    EVENTHANDLEFD copy = *static_cast<int*>(in->GetBuffer());
    KAWIpcEventKicker::SPtr kicker;
    KAWIpcEventWaiter::SPtr waiter;
    KInvariant(KAWIpcEventKicker::Create(allocator, KTL_TAG_TEST, copy, kicker) == STATUS_SUCCESS);
    KInvariant(KAWIpcEventWaiter::Create(allocator, KTL_TAG_TEST, waiter) == STATUS_SUCCESS);
    KInvariant(kicker->Kick() == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(waiter->WaitAsync(event, nullptr)) == STATUS_SUCCESS);
    KInvariant(KAWIpcEventWaiter::CleanupEventWaiter(copy) == STATUS_SUCCESS);
    KInvariant(KAWIpcEventWaiter::CleanupEventWaiter(event) == STATUS_SUCCESS);

    auto pending = pipe->ReceiveDataAsync(false, *in, received);
    KInvariant(ktl::SyncAwait(client->CloseAsync()) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(pending) == STATUS_CANCELLED);
    KInvariant(ktl::SyncAwait(server->peer->ReceiveDataAsync(false, *in, received)) == STATUS_PIPE_BROKEN);
    KInvariant(ktl::SyncAwait(server->CloseAsync()) == STATUS_SUCCESS);
}

static void CheckIpcListenerShutdown()
{
    // Rebinding the same abstract socket requires the previous accept to have drained.
    auto const address = (std::uint64_t{0x4b544c} << 32) | static_cast<unsigned>(getpid());
    for (int i = 0; i < 2; ++i)
    {
        KAWIpcServer::SPtr server;
        KInvariant(ktl::status::succeeded(KAWIpcServer::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, server)));
        // Close during recovery, then reuse the address with a normal pending accept.
        if (i == 0) { acceptFailures = 1; }
        KInvariant(ktl::status::succeeded(ktl::SyncAwait(server->OpenAsync(address))));
        if (i == 0) { KInvariant(failedAccepts.try_acquire_for(std::chrono::seconds(5))); }
        KInvariant(ktl::status::succeeded(ktl::SyncAwait(server->CloseAsync())));
    }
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
    // Fail the second worker when possible. Creation must join any worker already waiting for work.
    KThreadPool::SPtr failed;
    failPin = first == last ? 1 : 2;
    KInvariant(KThreadPool::Create(failed, allocator, KTL_TAG_TEST, 2) == ktl::status::unsuccessful);
    KInvariant(!failed && failPin == 0);

    // A single allowed CPU can be beyond the end of a fixed-size cpu_set_t.
    largeMask = true;
    KThreadPool::SPtr sparse;
    KInvariant(ktl::status::succeeded(KThreadPool::Create(sparse, allocator, KTL_TAG_TEST, 1)));
    KInvariant(!largeMask && sparse->GetThreadCount() == 1);
    sparse->Wait();

    for (std::uint32_t limit : {0u, 1u})
    {
        KThreadPool::SPtr pool;
        KInvariant(ktl::status::succeeded(KThreadPool::Create(pool, allocator, KTL_TAG_TEST, limit)));
        std::uint32_t count = (limit || first == last) ? 1 : 2;
        KInvariant(pool->GetThreadCount() == count);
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
    KInvariant(ktl::status::succeeded(KThreadPool::Create(pool, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 1)));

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
            pool->QueueWorkItem(local, true);
            submitted.SetEvent();
        }
    } batch;
    batch.pool = pool.RawPtr();
    pool->QueueWorkItem(batch);
    KInvariant(batch.submitted.WaitUntilSet(5000));
    std::jthread concurrentWait([&] { pool->Wait(); });
    pool->Wait();
    concurrentWait.join();
    pool->Wait();
    KInvariant(batch.completed == 2);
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
            CompleteOpen(STATUS_SUCCESS);
        }

        void OnDeferredClosing() override { closing.SetEvent(); }
        void OnServiceClose() override
        {
            ++closes;
            CompleteClose(result);
        }
    };

    KSharedPtr<Service> service = _new(KTL_TAG_TEST, KtlSystem::GlobalNonPagedAllocator()) Service();
    service->result = closeStatus;
    KServiceSynchronizer opened, closed;
    KInvariant(service->StartOpen(nullptr, opened.OpenCompletionCallback()) == STATUS_PENDING);
    KInvariant(opened.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(service->TryAcquireServiceActivity() && service->TryAcquireServiceActivity());
    KInvariant(service->StartClose(nullptr, closed.CloseCompletionCallback()) == STATUS_PENDING);
    KInvariant(service->closing.WaitUntilSet(5000));
    KInvariant(!service->TryAcquireServiceActivity());
    KInvariant(!service->ReleaseServiceActivity() && service->closes == 0);
    bool completed = true;
    KInvariant(closed.WaitForCompletion(0, &completed) == STATUS_IO_TIMEOUT && !completed);
    KInvariant(service->ReleaseServiceActivity());
    KInvariant(closed.WaitForCompletion(5000, &completed) == closeStatus && completed && service->closes == 1);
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
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    CheckLocks();
    CheckEvents();
    // Change only the affinity of a temporary pool creator.
    std::thread(CheckWorkerAffinity).join();
    CheckQueueDrain();
    CheckIpcEvents();
    CheckIpcPipes();
    CheckIpcListenerShutdown();
    CheckDeferredClose(STATUS_SUCCESS);
    CheckDeferredClose(STATUS_IO_TIMEOUT);
    auto& system = KtlSystem::GetDefaultKtlSystem();
    CheckLockHandoff(system);
    ktl::SyncAwait(CheckContinuation(system));
    KtlSystem::Shutdown();
    return 0;
}
