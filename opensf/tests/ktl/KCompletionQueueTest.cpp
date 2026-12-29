#include <condition_variable>
#include <cstdarg>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <map>
#include <mutex>
#include <unistd.h>
#include <ktl.h>
#include <KxmDevice.h>

namespace
{
    struct Port
    {
        std::condition_variable ready;
        std::deque<KXMCompletionEvent> events;
        unsigned workers = 0;
    };

    std::mutex lock;
    std::map<int, Port> ports;
    int nextPort = 1;
    int device = -1;
    thread_local int registeredPort = 0;
    unsigned failRegistration = 0;
}

// Exercise the real KXM ioctl adapter without requiring /dev/sfkxm on the host.
extern "C" int __real_open(const char*, int, ...);
extern "C" int __wrap_open(const char* path, int flags, ...)
{
    if (std::strcmp(path, KXM_DEVICE_FILE) == 0)
    {
        device = __real_open("/dev/null", flags);
        return device;
    }
    va_list args;
    va_start(args, flags);
    auto mode = (flags & O_CREAT) ? va_arg(args, mode_t) : 0;
    va_end(args);
    return __real_open(path, flags, mode);
}

extern "C" int __wrap_ioctl(int fd, unsigned long request, void* argument)
{
    KInvariant(fd == device);
    std::unique_lock guard(lock);
    if (request == KXM_CREATE_DESCRIPTOR)
    {
        auto& cmd = *static_cast<KXMOpenCommand*>(argument);
        KInvariant(cmd.Type == CompletionPort);
        cmd.Handle = nextPort++;
        ports.try_emplace(cmd.Handle);
        cmd.Status = STATUS_SUCCESS;
        return 0;
    }
    if (request == KXM_CLOSE_DESCRIPTOR)
    {
        auto& cmd = *static_cast<KXMCloseCommand*>(argument);
        auto& port = ports.at(cmd.Handle);
        KInvariant(port.workers == 0 && port.events.empty());
        ports.erase(cmd.Handle);
        cmd.Status = STATUS_SUCCESS;
        return 0;
    }
    KInvariant(request == KXM_EXECUTE_COMMAND);
    auto& cmd = *static_cast<KXMExecuteCommand*>(argument);
    auto& port = ports.at(cmd.Handle);
    auto& args = *static_cast<KXMCompletionPortExecute*>(cmd.Args);
    cmd.Status = STATUS_SUCCESS;
    switch (args.Command)
    {
    case RegisterThread:
        KInvariant(!registeredPort);
        if (failRegistration && --failRegistration == 0)
        {
            cmd.Status = STATUS_INSUFFICIENT_RESOURCES;
            break;
        }
        registeredPort = cmd.Handle;
        ++port.workers;
        break;
    case UnregisterThread:
        KInvariant(registeredPort == cmd.Handle);
        registeredPort = 0;
        --port.workers;
        break;
    case PostCompletionEvent:
        port.events.push_back(args.CompletionEvent);
        port.ready.notify_one();
        break;
    case GetCompletedEvent:
        KInvariant(registeredPort == cmd.Handle);
        port.ready.wait(guard, [&] { return !port.events.empty(); });
        args.CompletionEvent = port.events.front();
        port.events.pop_front();
        break;
    default:
        KInvariant(false);
    }
    return 0;
}

static void CheckStandaloneQueue()
{
    // Standalone KXM callers can post opaque keys even with no I/O request.
    auto port = KXMCreateIoCompletionPort(KXM_USER_EMULATION_FD, INVALID_HANDLE_VALUE, nullptr, 0, 1);
    KInvariant(port && port != INVALID_HANDLE_VALUE);
    OVERLAPPED request{};
    KInvariant(KXMPostQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, 13, 0, nullptr));
    KInvariant(KXMPostQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, 42, UINTPTR_MAX, &request));
    DWORD bytes;
    ULONG_PTR key;
    OVERLAPPED* received;
    KInvariant(KXMGetQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, &bytes, &key, &received, INFINITE));
    KInvariant(bytes == 13 && key == 0 && !received);
    KInvariant(KXMGetQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, &bytes, &key, &received, INFINITE));
    KInvariant(bytes == 42 && key == UINTPTR_MAX && received == &request);
    KInvariant(KXMCloseIoCompletionPort(KXM_USER_EMULATION_FD, port));
}

static void CheckDriverQueue(KtlSystem& system)
{
    auto& pool = system.DefaultThreadPool();
    KThreadPool::SPtr failed;
    failRegistration = pool.GetThreadCount() > 1 ? 2 : 1;
    KInvariant(!NT_SUCCESS(KThreadPool::Create(failed, system.NonPagedAllocator(), KTL_TAG_TEST, 2)));
    KInvariant(!failed && ports.size() == 1);

    KAutoResetEvent done;
    KThreadPool::ParameterizedWorkItem<KAutoResetEvent&> work(
        done, [](KAutoResetEvent& event) { event.SetEvent(); });
    pool.QueueWorkItem(work);
    KInvariant(done.WaitUntilSet(5000));

    ktl::KxmDevice shared;
    ULONG flags = KXMFLAG_USE_FILESYSTEM_ONLY;
    auto file = KXMCreateFile(shared.Get(), device, nullptr, nullptr, FALSE, BLOCK_NOFLUSH, 0, flags);
    KInvariant(file != INVALID_HANDLE_VALUE);
    void* registration = nullptr;
    auto callback = [](void* context, OVERLAPPED* request, DWORD error, ULONG bytes)
    {
        KInvariant(error == ERROR_IO_DEVICE && bytes == 0);
        KInvariant(static_cast<NTSTATUS>(request->Internal) == STATUS_UNEXPECTED_IO_ERROR);
        static_cast<KAutoResetEvent*>(context)->SetEvent();
    };
    KInvariant(NT_SUCCESS(pool.RegisterIoCompletionCallback(file, callback, &done, &registration)));
    HANDLE port;
    ULONG_PTR key;
    ULONG workers;
    KXMGetCompletionPortInfo(file, port, key, workers);
    KInvariant(workers == pool.GetThreadCount());
    OVERLAPPED request{};
    request.Internal = STATUS_UNEXPECTED_IO_ERROR;
    KInvariant(KXMPostQueuedCompletionStatus(shared.Get(), port, 0, key, &request));
    KInvariant(done.WaitUntilSet(5000));
    KInvariant(NT_SUCCESS(KXMCloseFile(shared.Get(), file)));
    pool.UnregisterIoCompletionCallback(registration);
}

int main()
{
    KInvariant(NT_SUCCESS(KtlSystem::Initialize()));
    CheckStandaloneQueue();
    CheckDriverQueue(KtlSystem::GetDefaultKtlSystem());
    KtlSystem::Shutdown();
    KInvariant(ports.empty() && fcntl(device, F_GETFD) == -1 && errno == EBADF);
}
