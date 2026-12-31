#include <cerrno>
#include <sys/socket.h>
#include <unistd.h>
#include <ktl.h>
#include <kawipc.h>

import std;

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

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    CheckIpcEvents();
    CheckIpcPipes();
    CheckIpcListenerShutdown();
    KtlSystem::Shutdown();
    return 0;
}
