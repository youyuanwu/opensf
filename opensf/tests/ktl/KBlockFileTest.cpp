#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
#include <ktl.h>

import std;

namespace fs = std::filesystem;
using File = KBlockFile;
using ktl::SyncAwait;
constexpr std::uint32_t block = File::BlockSize;

static std::atomic<unsigned> blockingWrites;
static std::atomic<bool> denyRing;
static std::atomic<bool> failBinding;
static std::atomic<int> delayedFlushError{-1};
static std::binary_semaphore flushStarted(0);
static std::binary_semaphore releaseFlush(0);

struct io_uring;
struct io_uring_params;
extern "C" int __real_io_uring_queue_init_params(unsigned, io_uring*, io_uring_params*);
extern "C" int __wrap_io_uring_queue_init_params(unsigned count, io_uring* ring, io_uring_params* params)
{
    if (denyRing) { return -EPERM; }
    return __real_io_uring_queue_init_params(count, ring, params);
}

extern "C" int __real_fstat(int, struct stat*);
extern "C" int __wrap_fstat(int fd, struct stat* info)
{
    if (!failBinding.exchange(false)) { return __real_fstat(fd, info); }
    errno = EIO;
    return -1;
}

extern "C" int __real_fsync(int);
extern "C" int __wrap_fsync(int fd)
{
    auto error = delayedFlushError.exchange(-1);
    if (error < 0) { return __real_fsync(fd); }
    KInvariant(!KtlSystem::GetDefaultKtlSystem().DefaultSystemThreadPool().IsCurrentThreadOwned());
    flushStarted.release();
    releaseFlush.acquire();
    if (!error) { return __real_fsync(fd); }
    errno = error;
    return -1;
}

extern "C" ssize_t __real_pwritev(int, const iovec*, int, off_t);
extern "C" ssize_t __wrap_pwritev(int fd, const iovec* buffers, int count, off_t offset)
{
    ++blockingWrites;
    return __real_pwritev(fd, buffers, count, offset);
}

static void CheckFailedOpen(KAllocator& allocator, const fs::path& directory)
{
    auto path = directory / "preserve";
    auto name = Utf8To16(path.native());
    File::SPtr file;
    auto open = [&](File::CreateDisposition disposition) {
        return SyncAwait(File::CreateAsync(name, false, disposition, File::eAlwaysUseFileSystem, 1,
            file, nullptr, allocator));
    };
    // Run before the first successful open initializes the shared Asio service.
    denyRing = true;
    for (auto disposition : {File::eCreateNew, File::eOpenAlways, File::eCreateAlways})
    {
        KInvariant(open(disposition) == STATUS_ACCESS_DENIED && !file && !fs::exists(path));
    }
    std::ofstream(path) << "unchanged";
    for (auto disposition : {File::eCreateAlways, File::eTruncateExisting})
    {
        KInvariant(open(disposition) == STATUS_ACCESS_DENIED && !file && fs::file_size(path) == 9);
    }
    denyRing = false;
    for (auto disposition : {File::eCreateAlways, File::eTruncateExisting})
    {
        failBinding = true;
        KInvariant(open(disposition) == STATUS_UNEXPECTED_IO_ERROR && !file && fs::file_size(path) == 9);
    }
    std::string contents;
    std::ifstream(path) >> contents;
    KInvariant(contents == "unchanged");
    KInvariant(open(File::eCreateAlways) == STATUS_SUCCESS && file->QueryFileSize() == 0 && fs::file_size(path) == 0);
}

static void CheckConcurrentFileTransfers(KAllocator& allocator, const fs::path& directory)
{
    constexpr std::uint32_t count = 48;
    std::array<File::SPtr, 2> files;
    for (size_t i = 0; i < files.size(); ++i)
    {
        auto name = Utf8To16((directory / std::to_string(i)).native());
        KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
            files[i], nullptr, allocator)) == STATUS_SUCCESS);
        KInvariant(SyncAwait(files[i]->SetFileSizeAsync(count * block)) == STATUS_SUCCESS);
    }
    auto writesBeforeTransfers = blockingWrites.load();

    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(ktl::status::succeeded(KIoBuffer::CreateSimple(count * block, storage, data, allocator)));
    auto bytes = static_cast<std::byte*>(data);
    std::array<KSynchronizer, count> done;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        // Leave gaps in each file so the block layer cannot merge adjacent requests.
        std::memset(bytes + i * block, i + 1, block);
        KInvariant(files[i % 2]->Transfer(File::eForeground, File::eWrite, i * block,
            bytes + i * block, block, done[i]) == STATUS_PENDING);
    }
    for (auto& completion : done) { KInvariant(completion.WaitForCompletion() == STATUS_SUCCESS); }
    KInvariant(blockingWrites == writesBeforeTransfers);
    std::memset(bytes, 0, count * block);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(files[i % 2]->Transfer(File::eForeground, File::eRead, i * block,
            bytes + i * block, block, done[i]) == STATUS_PENDING);
    }
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(done[i].WaitForCompletion() == STATUS_SUCCESS);
        KInvariant(std::all_of(bytes + i * block, bytes + (i + 1) * block,
            [i](auto byte) { return byte == static_cast<std::byte>(i + 1); }));
    }
}

static void CheckPacketReuse(KAllocator& allocator, const fs::path& directory)
{
    // One packet must be recycled to finish a transfer larger than 1 MiB.
    auto name = Utf8To16((directory / "reuse").native());
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t size = 1024 * 1024 + block;
    KInvariant(SyncAwait(file->SetFileSizeAsync(2 * size)) == STATUS_SUCCESS);
    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(size, storage, data, allocator) == STATUS_SUCCESS);
    std::memset(data, 0x3a, size);
    KInvariant(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, data, size)) == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->FlushAsync()) == STATUS_SUCCESS);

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
    KInvariant(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead,
        size, data, size)) == STATUS_SUCCESS);
    auto bytes = static_cast<std::byte*>(data);
    KInvariant(std::all_of(bytes, bytes + size, [](auto byte) { return byte == std::byte{0x3a}; }));
    KInvariant(file->SetSparseFile(true) == STATUS_SUCCESS);
    std::memset(data, 0, block);
    KInvariant(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead,
        0, data, block)) == STATUS_SUCCESS);
    KInvariant(std::all_of(bytes, bytes + block, [](auto byte) { return byte == std::byte{0x3a}; }));
    file->Close();
}

static void CheckSplitTransfer(KAllocator& allocator, const fs::path& directory)
{
    auto name = Utf8To16((directory / "split").native());
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        2, file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t packet = 1024 * 1024;
    KInvariant(SyncAwait(file->SetFileSizeAsync(packet)) == STATUS_SUCCESS);

    // The second element straddles two concurrently submitted packets.
    KIoBuffer::SPtr buffers;
    void* first;
    void* second;
    KInvariant(KIoBuffer::CreateSimple(packet - block, buffers, first, allocator) == STATUS_SUCCESS);
    KIoBufferElement::SPtr tail;
    KInvariant(KIoBufferElement::CreateNew(3 * block, tail, second, allocator) == STATUS_SUCCESS);
    buffers->AddIoBufferElement(*tail);
    File::TransferContext::SPtr context;
    KInvariant(file->AllocateTransfer(context) == STATUS_SUCCESS);
    auto transfer = [&](File::TransferType type) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type,
            0, *buffers, nullptr, context.RawPtr()));
    };
    // Hold the copy in the queue, then reuse its context for coroutine reads and writes.
    file->SetBackgroundQueueLength(0);
    KSynchronizer cancelled;
    KInvariant(file->Copy(File::eBackground, File::eLow, 0, block, first, block, cancelled,
        nullptr, context.RawPtr()) == STATUS_PENDING);
    KInvariant(context->Cancel());
    KInvariant(cancelled.WaitForCompletion(5000) == STATUS_CANCELLED);

    // Empty requests must complete without occupying the head of the queue.
    KIoBuffer::SPtr empty;
    KInvariant(KIoBuffer::CreateEmpty(empty, allocator) == STATUS_SUCCESS);
    KSynchronizer rejected;
    KInvariant(file->Transfer(File::eForeground, File::eRead, 0, *empty, rejected) == STATUS_PENDING);
    KInvariant(rejected.WaitForCompletion(5000) == STATUS_INVALID_PARAMETER);
    KInvariant(file->Transfer(File::eForeground, File::eRead, 0, first, 0, rejected) == STATUS_PENDING);
    KInvariant(rejected.WaitForCompletion(5000) == STATUS_INVALID_PARAMETER);

    // Only the second packet starts at EOF. Reuse the context after the failure.
    KInvariant(transfer(File::eRead) == STATUS_INTERNAL_ERROR);
    KInvariant(SyncAwait(file->SetFileSizeAsync(buffers->QuerySize())) == STATUS_SUCCESS);
    std::memset(first, 0x11, packet - block);
    std::memset(second, 0x22, 3 * block);
    KInvariant(transfer(File::eWrite) == STATUS_SUCCESS);
    std::memset(second, 0, 3 * block);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS);
    auto bytes = static_cast<std::byte*>(second);
    KInvariant(std::all_of(bytes, bytes + 3 * block, [](auto byte) { return byte == std::byte{0x22}; }));
    file->Close();
    KInvariant(transfer(File::eRead) == STATUS_INVALID_HANDLE);
}

static void CheckOpenAndResize(KAllocator& allocator, const fs::path& directory)
{
    auto path = directory / "data";
    auto renamed = directory / "renamed";
    auto name = Utf8To16(path.native());
    File::SPtr file;
    auto open = [&](File::CreateDisposition disposition, File::CreateOptions options = File::eAlwaysUseFileSystem) {
        return SyncAwait(File::CreateAsync(name, true, disposition, options, file, nullptr, allocator));
    };
    KInvariant(open(File::eCreateNew, File::eAvoidUseFileSystem) == STATUS_NOT_SUPPORTED && !fs::exists(path));
    KInvariant(open(File::eTruncateExisting) == STATUS_OBJECT_NAME_NOT_FOUND && !fs::exists(path));
    KSynchronizer sync;
    auto temporary = name + L"-unused";
    KInvariant(File::Create(std::wstring_view(temporary).substr(0, name.size()), true, File::eCreateNew,
        File::eAlwaysUseFileSystem, file, sync, nullptr, allocator) == STATUS_PENDING);
    temporary.assign(temporary.size(), L'?');
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS && file->IsWriteThrough());
    KInvariant(std::wstring_view(file->GetFileName()) == name);
    fs::rename(path, renamed);
    KInvariant(SyncAwait(file->SetFileSizeAsync(2 * block)) == STATUS_SUCCESS);
    KInvariant(fs::file_size(renamed) == 2 * block && !fs::exists(path));
    KInvariant(SyncAwait(file->SetEndOfFileAsync(block + 3)) == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->SetEndOfFileAsync(-1)) == STATUS_INVALID_PARAMETER);
    std::int64_t eof;
    KInvariant(SyncAwait(file->GetEndOfFileAsync(eof)) == STATUS_SUCCESS && eof == block + 3);
    KInvariant(SyncAwait(file->FlushAsync()) == STATUS_SUCCESS);
    file->Close();
    file->Close();
    KInvariant(SyncAwait(file->GetEndOfFileAsync(eof)) == STATUS_INVALID_HANDLE && eof == block + 3);
    KInvariant(SyncAwait(file->SetEndOfFileAsync(0)) == STATUS_INVALID_HANDLE);
    KInvariant(SyncAwait(file->FlushAsync()) == STATUS_INVALID_HANDLE);
    file.Reset();

    auto invalid = name;
    invalid.append(L"\0tail", 5);
    KInvariant(SyncAwait(File::CreateAsync(invalid, false, File::eCreateNew, file, nullptr, allocator))
        == STATUS_OBJECT_PATH_INVALID && !fs::exists(path));
    fs::rename(renamed, path);
    KInvariant(open(File::eTruncateExisting, File::eAvoidUseFileSystem) == STATUS_NOT_SUPPORTED);
    KInvariant(open(File::eCreateNew) == STATUS_OBJECT_NAME_COLLISION);
    KInvariant(open(File::eTruncateExisting, File::eReadOnly) == STATUS_ACCESS_DENIED);
    KInvariant(fs::file_size(path) == block + 3);
    failBinding = true;
    KInvariant(open(File::eOpenExisting) == STATUS_UNEXPECTED_IO_ERROR && !file);
    KInvariant(open(File::eOpenExisting, static_cast<File::CreateOptions>(File::eReadOnly | File::eAlwaysUseFileSystem))
        == STATUS_SUCCESS);
    KInvariant(file->QueryFileSize() == 2 * block);
    KInvariant(SyncAwait(file->SetFileSizeAsync(block)) == STATUS_ACCESS_DENIED);
    KInvariant(SyncAwait(file->FlushAsync()) == STATUS_ACCESS_DENIED);
    File::TransferContext::SPtr context;
    KInvariant(file->AllocateTransfer(context) == STATUS_SUCCESS);
    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(block, storage, data, allocator) == STATUS_SUCCESS);
    KInvariant(file->Transfer(File::eForeground, File::eRead, 0, *storage, sync, nullptr,
        context.RawPtr()) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, data, block, nullptr, context.RawPtr())) == STATUS_INVALID_HANDLE);
    KInvariant(context->Status() == STATUS_INVALID_HANDLE);
    KInvariant(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, *storage, nullptr, context.RawPtr())) == STATUS_ACCESS_DENIED);
    KInvariant(file->Transfer(File::eForeground, File::eWrite, 0, data, block, sync) == STATUS_ACCESS_DENIED);
    KInvariant(file->Copy(File::eForeground, block, 0, *storage, sync, nullptr,
        context.RawPtr()) == STATUS_ACCESS_DENIED);
    KInvariant(context->Status() == STATUS_INVALID_HANDLE);
    context.Reset();
    file.Reset();
    KInvariant(open(File::eTruncateExisting) == STATUS_SUCCESS && fs::file_size(path) == 0);

    // Close before the barrier runs. The async file must still own its descriptor.
    delayedFlushError = 0;
    KSynchronizer flushed;
    KInvariant(file->Flush(flushed) == STATUS_PENDING);
    KInvariant(flushStarted.try_acquire_for(std::chrono::seconds(5)));
    file->Close();
    KInvariant(file->SetSparseFile(true) == STATUS_INVALID_HANDLE);
    releaseFlush.release();
    KInvariant(flushed.WaitForCompletion(5000) == STATUS_SUCCESS);
}

static void CheckCreateAndPriorityHints(KAllocator& allocator, const fs::path& directory)
{
    auto path = directory / "create";
    auto name = Utf8To16(path.native());
    File::SPtr file;
    KSynchronizer done;
    KInvariant(File::CreateSparseFile(name, true, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, done, nullptr, allocator, KTL_TAG_TEST) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(file->IsSparseFile() && file->IsWriteThrough() && file->GetThisAllocationTag() == KTL_TAG_TEST);
    KInvariant(SyncAwait(file->SetFileSizeAsync(block)) == STATUS_SUCCESS);

    // A rejected open must not truncate the path or replace a live output handle.
    auto original = file.RawPtr();
    KInvariant(File::Create(name, false, File::eTruncateExisting, File::eAlwaysUseFileSystem,
        0, file, done, nullptr, allocator) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_INVALID_PARAMETER);
    KInvariant(file.RawPtr() == original && fs::file_size(path) == block);
    KInvariant(SyncAwait(File::CreateSparseFileAsync(name, false, File::eTruncateExisting,
        File::eAlwaysUseFileSystem, File::DefaultQueueDepth + 1, file, nullptr, allocator)) == STATUS_INVALID_PARAMETER);
    KInvariant(file.RawPtr() == original && fs::file_size(path) == block);

    // The filesystem selection takes precedence over the legacy raw-device flag.
    File::SPtr other;
    auto both = static_cast<File::CreateOptions>(File::eAlwaysUseFileSystem | File::eAvoidUseFileSystem);
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eOpenExisting, both, 1,
        other, nullptr, allocator)) == STATUS_SUCCESS);
    other.Reset();
    KInvariant(SyncAwait(File::CreateSparseFileAsync(name, false, File::eOpenExisting, File::eAvoidUseFileSystem,
        1, other, nullptr, allocator)) == STATUS_SUCCESS && other->IsSparseFile());

    File::SetSystemIoPriorityHintContext::SPtr hint;
    KInvariant(file->AllocateSetSystemIoPriorityHint(hint) == STATUS_SUCCESS);
    for (auto priority : {File::eLow, File::eHigh})
    {
        KInvariant(file->SetSystemIoPriorityHint(priority, done, nullptr, hint.RawPtr()) == STATUS_PENDING);
        KInvariant(done.WaitForCompletion(5000) == STATUS_NOT_SUPPORTED);
        KInvariant(file->GetSystemIoPriorityHint() == File::eNotDefined);
    }
}

static void CheckNonSparseGrowth(KAllocator& allocator, const fs::path& directory)
{
    auto name = Utf8To16((directory / "growth").native());
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, nullptr, allocator)) == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->SetFileSizeAsync(block)) == STATUS_SUCCESS);
    // Metadata EOF may be ahead of the logical size. Growth must initialize
    // that range too, including the tail beyond a full zero-fill chunk.
    constexpr std::uint32_t end = 1024 * 1024 + 2 * block;
    KInvariant(SyncAwait(file->SetEndOfFileAsync(end)) == STATUS_SUCCESS);
    KIoBuffer::SPtr buffer;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(block, buffer, data, allocator) == STATUS_SUCCESS);
    auto transfer = [&](File::TransferType type, std::uint32_t offset) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type, offset, data, block));
    };
    std::memset(data, 0x4a, block);
    for (auto offset : {0u, block, end - block}) { KInvariant(transfer(File::eWrite, offset) == STATUS_SUCCESS); }
    KInvariant(SyncAwait(file->SetFileSizeAsync(end)) == STATUS_SUCCESS);
    for (auto offset : {0u, block, end - block})
    {
        std::memset(data, 0xff, block);
        KInvariant(transfer(File::eRead, offset) == STATUS_SUCCESS);
        auto expected = offset ? std::byte{} : std::byte{0x4a};
        auto bytes = static_cast<std::byte*>(data);
        KInvariant(std::all_of(bytes, bytes + block, [expected](auto value) { return value == expected; }));
    }
}

static void CheckEndOfFileReuse(KAllocator& allocator, const fs::path& directory)
{
    File::SPtr first, second;
    KInvariant(SyncAwait(File::CreateAsync(Utf8To16((directory / "eof-first").native()), false,
        File::eCreateNew, first, nullptr, allocator)) == STATUS_SUCCESS);
    KInvariant(SyncAwait(File::CreateAsync(Utf8To16((directory / "eof-second").native()), false,
        File::eCreateNew, second, nullptr, allocator)) == STATUS_SUCCESS);
    KSynchronizer done;
    KInvariant(first->SetFileSize(block, done) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS && first->QueryFileSize() == block);

    File::EndOfFileContext::SPtr context;
    KInvariant(first->AllocateEndOfFileContext(context) == STATUS_SUCCESS);
    std::int64_t original = -1;
    KInvariant(first->GetEndOfFile(original, done, nullptr, context.RawPtr()) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS && original == block);

    // The receiver of each call, not the allocator of the context, selects the file.
    KInvariant(SyncAwait(second->SetEndOfFileAsync(17, nullptr, context.RawPtr())) == STATUS_SUCCESS);
    std::int64_t current = -1;
    KInvariant(SyncAwait(second->GetEndOfFileAsync(current, nullptr, context.RawPtr())) == STATUS_SUCCESS);
    KInvariant(current == 17 && original == block);
    KInvariant(SyncAwait(first->GetEndOfFileAsync(current, nullptr, context.RawPtr())) == STATUS_SUCCESS);
    KInvariant(current == block);
    KInvariant(second->SetEndOfFile(23, done, nullptr, context.RawPtr()) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(fs::file_size(directory / "eof-first") == block && fs::file_size(directory / "eof-second") == 23);
}

static void CheckFragmentedFile(KAllocator& allocator, const fs::path& directory)
{
    auto name = Utf8To16((directory / "fragmented").native());
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t count = 35;
    constexpr std::uint32_t size = 2 * block * count;
    KInvariant(SyncAwait(file->SetFileSizeAsync(size)) == STATUS_SUCCESS);
    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(block, storage, data, allocator) == STATUS_SUCCESS);
    auto read = [&](std::uint64_t offset) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead, offset, data, block));
    };
    KInvariant(read(size) == STATUS_INTERNAL_ERROR);
    std::memset(data, 0xff, block);
    KInvariant(read(size - block) == STATUS_SUCCESS);
    auto bytes = static_cast<std::byte*>(data);
    KInvariant(std::all_of(bytes, bytes + block, [](auto b) { return b == std::byte{}; }));
    File::TrimContext::SPtr trim;
    File::QueryAllocationsContext::SPtr query;
    KInvariant(file->AllocateTrim(trim) == STATUS_NOT_SUPPORTED);
    KInvariant(file->AllocateQueryAllocations(query) == STATUS_NOT_SUPPORTED);
    KInvariant(file->SetSparseFile(true) == STATUS_SUCCESS);
    KInvariant(file->IsSparseFile());
    KInvariant(file->AllocateTrim(trim) == STATUS_SUCCESS);
    KInvariant(file->AllocateQueryAllocations(query) == STATUS_SUCCESS);
    KSynchronizer done;
    KInvariant(file->Trim(block, block, done, nullptr, trim.RawPtr()) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_INVALID_PARAMETER);
    for (std::uint32_t offset = block; offset < size; offset += 2 * block)
    {
        KInvariant(SyncAwait(file->TrimAsync(offset, offset + block, nullptr, trim.RawPtr())) == STATUS_SUCCESS);
    }
    std::vector<File::AllocatedRange> prefix;
    KInvariant(file->QueryAllocations(0, block, prefix, done, nullptr, query.RawPtr()) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS && prefix.size() == 1);
    std::vector<File::AllocatedRange> ranges;
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, size, ranges, nullptr, query.RawPtr())) == STATUS_SUCCESS);
    KInvariant(ranges.size() == count && prefix.size() == 1);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(ranges[i].Offset == 2 * block * i && ranges[i].Length == block);
    }
    file->Close();
    KInvariant(read(0) == STATUS_INVALID_HANDLE);
}

static void CheckDiskBlockDevice(KAllocator& allocator, const fs::path& directory)
{
    auto name = Utf8To16(fs::absolute(directory / "device").native());
    KGuid id;
    id.CreateNew();
    KBlockDevice::SPtr device;
    KSynchronizer done;
    auto mount = [&](bool create) {
        KInvariant(KBlockDevice::CreateDiskBlockDevice(id, create ? 3 * block : 0, true, create, name,
            device, done, nullptr, allocator, KTL_TAG_TEST, true) == STATUS_PENDING);
        KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
        KBlockDevice::DeviceAttributes attributes;
        device->QueryDeviceAttributes(attributes);
        KInvariant(attributes.DeviceId == id && attributes.DeviceSize == 3 * block);
        KInvariant(attributes.IsPersistent && attributes.IsWriteThrough);
    };
    mount(true);
    KIoBuffer::SPtr data, result;
    void* bytes;
    KInvariant(KIoBuffer::CreateSimple(block, data, bytes, allocator) == STATUS_SUCCESS);
    {
        KAsyncContextBase::SPtr read, write, flush;
        KInvariant(device->AllocateReadContext(read) == STATUS_SUCCESS);
        KInvariant(device->AllocateWriteContext(write) == STATUS_SUCCESS);
        KInvariant(device->AllocateFlushContext(flush) == STATUS_SUCCESS);
        for (auto value : {0x35, 0x71})
        {
            std::memset(bytes, value, block);
            KInvariant(device->Write(File::eForeground, File::eNormal, 2 * block, *data, done, nullptr, write) == STATUS_PENDING);
            KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
            KInvariant(device->Read(2 * block, block, result, done, nullptr, read) == STATUS_PENDING);
            KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
            KInvariant(result->QueryNumberOfIoBufferElements() == 1);
            KInvariant(std::memcmp(result->First()->GetBuffer(), bytes, block) == 0);
        }
        KInvariant(device->Flush(done, nullptr, flush) == STATUS_PENDING);
        KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    }
    device->Close();
    device.Reset();
    mount(false);

    KAsyncContextBase::SPtr split;
    KInvariant(ktl::status::succeeded(device->AllocateNonContiguousReadContext(split)));
    KInvariant(device->Read(3 * block, block, result, done) == STATUS_INVALID_PARAMETER);
    KInvariant(device->Read(UINT64_MAX - block + 1, block, result, done) == STATUS_INVALID_PARAMETER);
    KInvariant(device->ReadNonContiguous(0, 3 * block, 0, result, done) == STATUS_INVALID_PARAMETER);
    KInvariant(device->ReadNonContiguous(0, 3 * block, 2 * block, result, done, nullptr, split) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(result->QuerySize() == 3 * block && result->QueryNumberOfIoBufferElements() == 2);
    auto first = result->First();
    auto last = result->Next(*first);
    KInvariant(first->QuerySize() == 2 * block && last->QuerySize() == block);
    KInvariant(std::memcmp(last->GetBuffer(), bytes, block) == 0);

    KAsyncContextBase::SPtr trim;
    KInvariant(device->AllocateTrimContext(trim) == STATUS_SUCCESS);
    KInvariant(device->Trim(2 * block, 3 * block, done, nullptr, trim) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    KInvariant(device->Read(2 * block, block, result, done) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS);
    std::memset(bytes, 0, block);
    KInvariant(std::memcmp(result->First()->GetBuffer(), bytes, block) == 0);
    device->Close();
}

static void CheckSparseTransfers(KAllocator& allocator, const fs::path& directory)
{
    auto path = directory / "sparse";
    auto name = Utf8To16(path.native());
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateSparseFileAsync(name, false, File::eCreateNew, file, nullptr, allocator))
        == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->SetFileSizeAsync(4 * block)) == STATUS_SUCCESS);
    KIoBuffer::SPtr buffers;
    void* first;
    void* second;
    KInvariant(ktl::status::succeeded(KIoBuffer::CreateSimple(block, buffers, first, allocator)));
    KIoBufferElement::SPtr element;
    KInvariant(ktl::status::succeeded(KIoBufferElement::CreateNew(block, element, second, allocator)));
    buffers->AddIoBufferElement(*element);
    std::memset(first, 0x25, block);
    std::memset(second, 0x42, block);
    auto transfer = [&](File::TransferType type) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type, 0, *buffers));
    };
    KInvariant(transfer(File::eWrite) == STATUS_SUCCESS);
    File::FlushContext::SPtr flush;
    KInvariant(file->AllocateFlush(flush) == STATUS_SUCCESS);
    KSynchronizer flushed;
    delayedFlushError = ENOSPC;
    KInvariant(file->Flush(flushed, nullptr, flush.RawPtr()) == STATUS_PENDING);
    KInvariant(flushStarted.try_acquire_for(std::chrono::seconds(5)));
    // A blocked durability barrier must not prevent same-file I/O from completing.
    KSynchronizer read;
    KInvariant(file->Transfer(File::eForeground, File::eRead, 0, first, block, read) == STATUS_PENDING);
    KInvariant(read.WaitForCompletion(5000) == STATUS_SUCCESS);
    releaseFlush.release();
    KInvariant(flushed.WaitForCompletion(5000) == STATUS_DISK_FULL);
    KInvariant(SyncAwait(file->FlushAsync(nullptr, flush.RawPtr())) == STATUS_SUCCESS);
    std::memset(first, 0, block);
    std::memset(second, 0, block);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS);
    auto filled = [](void* buffer, unsigned char value) {
        auto bytes = static_cast<std::byte*>(buffer);
        return std::all_of(bytes, bytes + block, [value](auto byte) { return byte == std::byte{value}; });
    };
    KInvariant(filled(first, 0x25) && filled(second, 0x42));

    KSynchronizer sync;
    KInvariant(file->Copy(File::eForeground, block, 3 * block, first, block, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->TrimAsync(block, 3 * block)) == STATUS_SUCCESS);
    KInvariant(fs::file_size(path) == 4 * block);
    std::vector<File::AllocatedRange> ranges;
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, 4 * block, ranges)) == STATUS_SUCCESS);
    KInvariant(ranges.size() == 2);
    KInvariant(ranges[0].Offset == 0 && ranges[0].Length == block);
    KInvariant(ranges[1].Offset == 3 * block && ranges[1].Length == block);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS && filled(first, 0x25) && filled(second, 0));

    File::NoScatterGather = true;
    file->SetBackgroundQueueLength(1);
    KInvariant(file->Copy(File::eBackground, 2 * block, 0, *buffers, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion(5000) == STATUS_SUCCESS);
    File::NoScatterGather = false;
    std::memset(first, 0xff, block);
    std::memset(second, 0xff, block);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS && filled(first, 0) && filled(second, 0x42));
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    char directory[] = "ktl-block-XXXXXX";
    KInvariant(mkdtemp(directory));
    KFinally([&] { fs::remove_all(directory); });
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckFailedOpen(allocator, directory);
    CheckConcurrentFileTransfers(allocator, directory);
    CheckPacketReuse(allocator, directory);
    CheckSplitTransfer(allocator, directory);
    CheckOpenAndResize(allocator, directory);
    CheckCreateAndPriorityHints(allocator, directory);
    CheckNonSparseGrowth(allocator, directory);
    CheckEndOfFileReuse(allocator, directory);
    CheckFragmentedFile(allocator, directory);
    CheckDiskBlockDevice(allocator, directory);
    CheckSparseTransfers(allocator, directory);
    KtlSystem::Shutdown();
}
