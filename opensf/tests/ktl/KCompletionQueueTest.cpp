#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <cstdlib>
#include <unistd.h>
#include <ktl.h>
#include <palerr.h>
#include <KXMApi.h>
#include <KxmCompletionQueue.h>
#include <KxmDevice.h>

import std;
import opensf.os.error;
import opensf.win32.errors;
import opensf.win32.records;
import opensf.win32.scalars;

// The mock and client share KUShared.h, so the mock alone cannot detect driver ABI drift.
static_assert(sizeof(KXMOpenCommand) == 24 && sizeof(KXMAssociationCommand) == 24);
static_assert(sizeof(KXMCloseCommand) == 16 && sizeof(KXMExecuteCommand) == 16);
static_assert(sizeof(KXMCompletionEvent) == 32 && offsetof(KXMCompletionEvent, CompletionKey) == 8);
static_assert(offsetof(KXMCompletionEvent, DataXfred) == 16 && offsetof(KXMCompletionEvent, Overlapped) == 24);
static_assert(sizeof(KXMCompletionPortExecute) == 40 && offsetof(KXMCompletionPortExecute, CompletionEvent) == 8);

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
    constexpr int fileDescriptor = 4096;
    thread_local int registeredPort = 0;
    unsigned failRegistration = 0;
    std::atomic<unsigned> ioPosts = 0;
    std::atomic<unsigned> workPosts = 0;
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
    if (fd == -1)
    {
        errno = EBADF;
        return -1;
    }
    KInvariant(fd == device);
    std::unique_lock guard(lock);
    if (request == KXM_CREATE_DESCRIPTOR)
    {
        auto& cmd = *static_cast<KXMOpenCommand*>(argument);
        if (cmd.Type == EventFile)
        {
            cmd.Handle = fileDescriptor;
            cmd.Status = STATUS_SUCCESS;
            return 0;
        }
        KInvariant(cmd.Type == CompletionPort);
        cmd.Handle = nextPort++;
        ports.try_emplace(cmd.Handle);
        cmd.Status = STATUS_SUCCESS;
        return 0;
    }
    if (request == KXM_CLOSE_DESCRIPTOR)
    {
        auto& cmd = *static_cast<KXMCloseCommand*>(argument);
        if (cmd.Handle == fileDescriptor)
        {
            cmd.Status = STATUS_SUCCESS;
            return 0;
        }
        auto& port = ports.at(cmd.Handle);
        KInvariant(port.workers == 0 && port.events.empty());
        ports.erase(cmd.Handle);
        cmd.Status = STATUS_SUCCESS;
        return 0;
    }
    if (request == KXM_ASSOCIATE_FILE_WITH_COMP_PORT)
    {
        auto& cmd = *static_cast<KXMAssociationCommand*>(argument);
        KInvariant(cmd.Handle == fileDescriptor && ports.contains(cmd.CPortHandle));
        cmd.Status = STATUS_SUCCESS;
        return 0;
    }
    KInvariant(request == KXM_EXECUTE_COMMAND);
    auto& cmd = *static_cast<KXMExecuteCommand*>(argument);
    if (cmd.Handle == fileDescriptor)
    {
        auto& transfer = *static_cast<KXMFileExecute*>(cmd.Args);
        KInvariant(transfer.NumIov == 1 && transfer.Iov[0].PhysicalAddress == 0x100002000ULL);
        cmd.Status = transfer.Command == ReadKXMFile ? STATUS_SUCCESS : STATUS_DISK_FULL;
        return 0;
    }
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
        if (args.CompletionEvent.Overlapped) { ++ioPosts; }
        else if (args.CompletionEvent.CompletionKey) { ++workPosts; }
        port.events.push_back(args.CompletionEvent);
        port.ready.notify_one();
        break;
    case GetCompletedEvent:
        KInvariant(registeredPort == cmd.Handle);
        if (!args.MilliSecondsTimeout && port.events.empty())
        {
            cmd.Status = STATUS_TIMEOUT;
            break;
        }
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
    auto port = KXMCreateIoCompletionPort(KXM_USER_EMULATION_FD, opensf::win32::InvalidHandleValue, nullptr, 0, 1);
    KInvariant(port && port != opensf::win32::InvalidHandleValue);
    OVERLAPPED request{};
    KInvariant(KXMPostQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, 13, 0, nullptr));
    KInvariant(KXMPostQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, 42, UINTPTR_MAX, &request));
    std::uint32_t bytes;
    std::uintptr_t key;
    OVERLAPPED* received;
    KInvariant(KXMGetQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, &bytes, &key, &received, opensf::win32::Infinite));
    KInvariant(bytes == 13 && key == 0 && !received);
    KInvariant(KXMGetQueuedCompletionStatus(KXM_USER_EMULATION_FD, port, &bytes, &key, &received, opensf::win32::Infinite));
    KInvariant(bytes == 42 && key == UINTPTR_MAX && received == &request);
    KInvariant(KXMCloseIoCompletionPort(KXM_USER_EMULATION_FD, port));
}

static void CheckUserTransfers()
{
    auto emulated = KXM_USER_EMULATION_FD;
    auto port = KXMCreateIoCompletionPort(emulated, opensf::win32::InvalidHandleValue, nullptr, 0, 1);
    std::uint32_t flags = 0;
    char path[] = "ktl-transfer-XXXXXX";
    int fd = mkstemp(path);
    KInvariant(fd >= 0 && unlink(path) == 0);
    auto file = KXMCreateFile(emulated, fd, nullptr, nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(file != opensf::win32::InvalidHandleValue && port);
    KInvariant(flags == KXMFLAG_USE_FILESYSTEM_ONLY);
    KInvariant(KXMCreateIoCompletionPort(emulated, file, port, UINTPTR_MAX, 1) == port);
    KInvariant(!KXMCreateIoCompletionPort(emulated, file, port, 0, 1));
    KInvariant(opensf::os::last_error() == opensf::win32::AlreadyAssigned);

    const auto page = getpagesize();
    std::vector<std::byte> data(2 * page);
    data[page + 1] = std::byte{'B'};
    KXMFileOffset fragments[] = {{reinterpret_cast<std::uintptr_t>(data.data()), 0, 1},
                                 {reinterpret_cast<std::uintptr_t>(data.data() + page), 0, 1}};
    OVERLAPPED request{};
    request.OffsetHigh = 1;
    request.Offset = 0x2000;
    KInvariant(KXMWriteFileGatherAsync(emulated, file, fragments, KXM_MAX_FILE_SG + 1, &request)
        == STATUS_INVALID_PARAMETER);
    KInvariant(KXMWriteFileGatherAsync(emulated, file, fragments, 2, &request) == STATUS_PENDING);
    auto result = ktl::kxm::Take(emulated, port, opensf::win32::Infinite);
    KInvariant(result && result->Request == &request && result->Key == UINTPTR_MAX);
    KInvariant(request.Internal == STATUS_SUCCESS && request.InternalHigh == 2 * page && result->Bytes == 2 * page);
    std::byte marker{};
    KInvariant(pread(fd, &marker, 1, 0x100002000LL + page + 1) == 1 && marker == std::byte{'B'});
    KInvariant(close(fd) == 0);

    int full = open("/dev/full", O_WRONLY | O_CLOEXEC);
    KInvariant(full >= 0);
    auto failing = KXMCreateFile(emulated, full, nullptr, nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(failing != opensf::win32::InvalidHandleValue && close(full) == 0);
    KInvariant(KXMCreateIoCompletionPort(emulated, failing, port, UINTPTR_MAX, 1) == port);
    KInvariant(KXMWriteFileAsync(emulated, failing, data.data(), 1, &request) == STATUS_PENDING);
    result = ktl::kxm::Take(emulated, port, opensf::win32::Infinite);
    KInvariant(result && result->Request == &request && result->Bytes == 0);
    KInvariant(static_cast<ktl::StatusCode>(request.Internal) == STATUS_DISK_FULL && request.InternalHigh == 0);
    KInvariant(KXMCloseFile(emulated, failing) == STATUS_SUCCESS);

    // EOF must not inherit the last write's ENOSPC.
    request.Offset += 2 * page;
    KInvariant(KXMReadFileAsync(emulated, file, data.data(), 1, &request) == STATUS_PENDING);
    result = ktl::kxm::Take(emulated, port, opensf::win32::Infinite);
    KInvariant(result && result->Request == &request && result->Bytes == 0);
    KInvariant(static_cast<ktl::StatusCode>(request.Internal) == STATUS_INTERNAL_ERROR);
    KInvariant(KXMCloseFile(emulated, file) == STATUS_SUCCESS);

    // Reusing the caller's descriptor for /dev/null must not change the token's file.
    int source = open("/dev/zero", O_RDONLY | O_CLOEXEC);
    KInvariant(source >= 0);
    file = KXMCreateFile(emulated, source, nullptr, nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(file != opensf::win32::InvalidHandleValue);
    KInvariant(KXMCreateIoCompletionPort(emulated, file, port, 42, 1) == port);
    KInvariant(dup2(device, source) == source);
    KInvariant(KXMReadFileAsync(emulated, file, data.data(), 1, &request) == STATUS_PENDING);
    result = ktl::kxm::Take(emulated, port, opensf::win32::Infinite);
    KInvariant(result && result->Key == 42 && result->Bytes == page && request.Internal == STATUS_SUCCESS);
    KInvariant(KXMCloseFile(emulated, file) == STATUS_SUCCESS);
    KInvariant(close(source) == 0);
    KInvariant(KXMCloseIoCompletionPort(emulated, port));
}

static void CheckCompletionErrors()
{
    ktl::KxmDevice shared;
    auto port = KXMCreateIoCompletionPort(shared.Get(), opensf::win32::InvalidHandleValue, nullptr, 0, 1);
    KInvariant(port && KXMRegisterCompletionThread(shared.Get(), port));

    auto invalid = ktl::kxm::Take(opensf::win32::InvalidHandleValue, port, 0);
    KInvariant(!invalid && invalid.error() == std::errc::bad_file_descriptor);
    auto timeout = ktl::kxm::Take(shared.Get(), port, 0);
    KInvariant(!timeout && timeout.error() == opensf::os::windows_error_code(opensf::win32::Timeout));

    OVERLAPPED request{};
    OVERLAPPED* received = &request;
    std::uint32_t bytes = 0;
    std::uintptr_t key = 0;
    KInvariant(!KXMGetQueuedCompletionStatus(shared.Get(), port, &bytes, &key, &received, 0));
    KInvariant(!received && opensf::os::last_error() == opensf::win32::Timeout);
    KInvariant(!KXMPostQueuedCompletionStatus(opensf::win32::InvalidHandleValue, port, 0, 0, nullptr));
    KInvariant(opensf::os::last_error() == opensf::win32::InvalidHandle);

    request.Internal = STATUS_UNEXPECTED_IO_ERROR;
    KInvariant(KXMPostQueuedCompletionStatus(shared.Get(), port, 0, 37, &request));
    KInvariant(!KXMGetQueuedCompletionStatus(shared.Get(), port, &bytes, &key, &received, 0));
    KInvariant(received == &request && key == 37 && opensf::os::last_error() == opensf::win32::IoDevice);
    KInvariant(KXMUnregisterCompletionThread(shared.Get(), port));
    KInvariant(KXMCloseIoCompletionPort(shared.Get(), port));
}

static void CheckEventFileStatus()
{
    ktl::KxmDevice shared;
    std::uint32_t flags = 0;
    auto file = KXMCreateFile(shared.Get(), -1, "test", nullptr, true, EVENT_CONSUMER, 0, flags);
    KInvariant(file != opensf::win32::InvalidHandleValue);
    OVERLAPPED request{};
    request.OffsetHigh = 1;
    request.Offset = 0x2000;
    KXMFileOffset fragment{0, 0x100002000ULL, 1};
    KInvariant(KXMReadFileAsync(shared.Get(), file, nullptr, 1, &request) == STATUS_SUCCESS);
    KInvariant(KXMReadFileScatterAsync(shared.Get(), file, &fragment, 1, &request) == STATUS_PENDING);
    KInvariant(KXMWriteFileGatherAsync(shared.Get(), file, &fragment, 1, &request) == STATUS_DISK_FULL);
    KInvariant(KXMWriteFileAsync(opensf::win32::InvalidHandleValue, file, nullptr, 1, &request) == STATUS_INVALID_HANDLE);
    KInvariant(KXMCloseFile(shared.Get(), file) == STATUS_SUCCESS);
}

static void CheckFilesystemWithDriver()
{
    ktl::KxmDevice shared;
    for (auto dev : {shared.Get(), KXM_USER_EMULATION_FD})
    {
        std::uint32_t flags = KXMFLAG_AVOID_FILESYSTEM;
        auto raw = KXMCreateFile(dev, device, "test", nullptr, false, BLOCK_NOFLUSH, 0, flags);
        KInvariant(raw == opensf::win32::InvalidHandleValue && opensf::os::last_error() == WinError::not_supported);
        flags |= KXMFLAG_USE_FILESYSTEM_ONLY;
        auto filesystem = KXMCreateFile(dev, device, "test", nullptr, false, BLOCK_NOFLUSH, 0, flags);
        KInvariant(filesystem != opensf::win32::InvalidHandleValue);
        KInvariant(KXMCloseFile(dev, filesystem) == STATUS_SUCCESS);
    }
    std::uint32_t flags = 0;
    auto invalid = KXMCreateFile(KXM_INVALID_HANDLE_VALUE, device, "test", nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(invalid == opensf::win32::InvalidHandleValue && opensf::os::last_error() == WinError::invalid_handle);
    auto token = KXMCreateFile(shared.Get(), device, "test", nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(token != opensf::win32::InvalidHandleValue && flags == KXMFLAG_USE_FILESYSTEM_ONLY);
    auto port = KXMCreateIoCompletionPort(shared.Get(), token, nullptr, 123, 1);
    KInvariant(port && KXMRegisterCompletionThread(shared.Get(), port));
    ktl::IoRequest request{};
    std::vector<std::byte> data(getpagesize());
    KInvariant(KXMReadFileAsync(shared.Get(), token, data.data(), 1, &request) == STATUS_PENDING);
    auto completion = ktl::kxm::Take(shared.Get(), port, opensf::win32::Infinite);
    KInvariant(completion && completion->Key == 123 && completion->Request == &request);
    KInvariant(request.Status() == STATUS_INTERNAL_ERROR);
    KInvariant(KXMUnregisterCompletionThread(shared.Get(), port));
    KInvariant(KXMCloseFile(shared.Get(), token) == STATUS_SUCCESS);
    KInvariant(KXMCloseIoCompletionPort(shared.Get(), port));
}

static void CheckDirectBlockTransfers()
{
    char path[] = "ktl-asio-XXXXXX";
    int fd = mkstemp(path);
    KInvariant(fd >= 0 && close(fd) == 0);
    KFinally([&] { unlink(path); });

    // A single packet must be recycled to finish a transfer larger than 1 MiB.
    using File = KBlockFile;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    File::SPtr file;
    KInvariant(ktl::SyncAwait(File::CreateAsync(Utf8To16(path), false, File::eOpenExisting,
        File::eAlwaysUseFileSystem, 1, file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t size = 1024 * 1024 + File::BlockSize;
    KInvariant(ktl::SyncAwait(file->SetFileSizeAsync(2 * size)) == STATUS_SUCCESS);
    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(size, storage, data, allocator) == STATUS_SUCCESS);
    auto before = ioPosts.load();
    auto workBefore = workPosts.load();
    std::memset(data, 0x3a, size);
    KInvariant(ktl::SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, data, size)) == STATUS_SUCCESS);
    KInvariant(ktl::SyncAwait(file->FlushAsync()) == STATUS_SUCCESS);

    // The caller still completes on its KTL system pool, without bouncing
    // each packet through the dedicated pool's driver queue.
    struct CopyCompletion : KSynchronizer
    {
        void OnCompletion(KAsyncContextBase*, KAsyncContextBase&) override
        {
            KInvariant(KtlSystem::GetDefaultKtlSystem().DefaultSystemThreadPool().IsCurrentThreadOwned());
        }
    } copied;
    std::memset(data, 0, size);
    KInvariant(file->Copy(File::eForeground, 0, size, data, size, copied) == STATUS_PENDING);
    KInvariant(copied.WaitForCompletion(5000) == STATUS_SUCCESS);
    std::memset(data, 0, size);
    KInvariant(ktl::SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead,
        size, data, size)) == STATUS_SUCCESS);
    auto bytes = static_cast<std::byte*>(data);
    KInvariant(std::all_of(bytes, bytes + size, [](auto byte) { return byte == std::byte{0x3a}; }));
    KInvariant(ioPosts == before && workPosts == workBefore);

    // Only an explicit query allocates the legacy handle, even after sparse conversion.
    KInvariant(file->SetSparseFile(true) == STATUS_SUCCESS);
    ktl::KxmDevice shared;
    auto& paged = KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator();
    auto allocations = paged.GetAllocsRemaining();
    void* token;
    file->QueryFileHandle(token);
    KInvariant(paged.GetAllocsRemaining() == allocations + 1);
    KInvariant(token && KXMFlushBuffersFile(shared.Get(), token) == STATUS_SUCCESS);
    KXMHandle port;
    std::uintptr_t key;
    std::uint32_t workers;
    KXMGetCompletionPortInfo(token, port, key, workers);
    KInvariant(port && key && workers == KtlSystem::GetDefaultKtlSystem().DefaultThreadPool().GetThreadCount());
    KInvariant(KXMRegisterCompletionThread(shared.Get(), port));
    OVERLAPPED request{};
    std::memset(data, 0, File::BlockSize);
    KInvariant(KXMReadFileAsync(shared.Get(), token, data, 1, &request) == STATUS_PENDING);
    auto result = ktl::kxm::Take(shared.Get(), port, 5000);
    KInvariant(result && result->Request == &request && result->Key == key && result->Bytes == File::BlockSize);
    KInvariant(request.Internal == STATUS_SUCCESS && bytes[0] == std::byte{0x3a});
    KInvariant(KXMUnregisterCompletionThread(shared.Get(), port));
    file->Close();
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (paged.GetAllocsRemaining() != allocations)
    {
        KInvariant(std::chrono::steady_clock::now() < deadline);
        std::this_thread::yield();
    }
}

static void CheckDriverQueue(KtlSystem& system)
{
    auto& pool = system.DefaultThreadPool();
    KThreadPool::SPtr failed;
    failRegistration = pool.GetThreadCount() > 1 ? 2 : 1;
    KInvariant(!ktl::status::succeeded(KThreadPool::Create(failed, system.NonPagedAllocator(), KTL_TAG_TEST, 2)));
    KInvariant(!failed && ports.size() == 1);

    KAutoResetEvent done;
    KThreadPool::ParameterizedWorkItem<KAutoResetEvent&> work(
        done, [](KAutoResetEvent& event) { event.SetEvent(); });
    pool.QueueWorkItem(work);
    KInvariant(done.WaitUntilSet(5000));

    ktl::KxmDevice shared;
    std::uint32_t flags = KXMFLAG_USE_FILESYSTEM_ONLY;
    auto file = KXMCreateFile(shared.Get(), device, nullptr, nullptr, false, BLOCK_NOFLUSH, 0, flags);
    KInvariant(file != opensf::win32::InvalidHandleValue);
    void* registration = nullptr;
    auto callback = [](void* context, OVERLAPPED* request, std::uint32_t error, std::uint32_t bytes)
    {
        KInvariant(error == opensf::win32::IoDevice && bytes == 0);
        KInvariant(static_cast<ktl::StatusCode>(request->Internal) == STATUS_UNEXPECTED_IO_ERROR);
        static_cast<KAutoResetEvent*>(context)->SetEvent();
    };
    KInvariant(ktl::status::succeeded(pool.RegisterIoCompletionCallback(file, callback, &done, &registration)));
    KXMHandle port;
    std::uintptr_t key;
    std::uint32_t workers;
    KXMGetCompletionPortInfo(file, port, key, workers);
    KInvariant(workers == pool.GetThreadCount());
    OVERLAPPED request{};
    request.Internal = STATUS_UNEXPECTED_IO_ERROR;
    KInvariant(KXMPostQueuedCompletionStatus(shared.Get(), port, 0, key, &request));
    KInvariant(done.WaitUntilSet(5000));
    KInvariant(ktl::status::succeeded(KXMCloseFile(shared.Get(), file)));
    pool.UnregisterIoCompletionCallback(registration);
}

int main()
{
    KInvariant(ktl::status::succeeded(KtlSystem::Initialize()));
    CheckStandaloneQueue();
    CheckDirectBlockTransfers();
    CheckUserTransfers();
    CheckCompletionErrors();
    CheckEventFileStatus();
    CheckFilesystemWithDriver();
    CheckDriverQueue(KtlSystem::GetDefaultKtlSystem());
    KtlSystem::Shutdown();
    KInvariant(ports.empty() && fcntl(device, F_GETFD) == -1 && errno == EBADF);
}
