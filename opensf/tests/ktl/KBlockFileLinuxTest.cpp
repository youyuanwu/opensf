#include <cerrno>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
#include "KtlTestDirectory.h"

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

static void CheckFailedOpen(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("preserve");
    auto name = directory.path("preserve");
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
    for (auto disposition : {File::eCreateAlways, File::eTruncateExisting, File::eOpenExisting})
    {
        failBinding = true;
        KInvariant(open(disposition) == STATUS_UNEXPECTED_IO_ERROR && !file && fs::file_size(path) == 9);
    }
    std::string contents;
    std::ifstream(path) >> contents;
    KInvariant(contents == "unchanged");
    KInvariant(open(File::eCreateAlways) == STATUS_SUCCESS && file->QueryFileSize() == 0 && fs::file_size(path) == 0);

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

static void CheckDelayedFlush(KAllocator& allocator, const KtlTestDirectory& directory)
{
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateSparseFileAsync(directory.path("flush"), false, File::eCreateNew,
        file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t count = 48;
    KInvariant(SyncAwait(file->SetFileSizeAsync(2 * count * block)) == STATUS_SUCCESS);
    KIoBuffer::SPtr storage;
    void* data;
    KInvariant(KIoBuffer::CreateSimple(block, storage, data, allocator) == STATUS_SUCCESS);
    std::memset(data, 0x25, block);
    std::array<KSynchronizer, count> done;
    auto writesBeforeTransfers = blockingWrites.load();
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(file->Transfer(File::eForeground, File::eWrite, 2 * i * block, data, block, done[i]) == STATUS_PENDING);
    }
    for (auto& completion : done) { KInvariant(completion.WaitForCompletion(5000) == STATUS_SUCCESS); }
    KInvariant(blockingWrites == writesBeforeTransfers);

    File::FlushContext::SPtr flush;
    KInvariant(file->AllocateFlush(flush) == STATUS_SUCCESS);
    KSynchronizer flushed;
    delayedFlushError = ENOSPC;
    KInvariant(file->Flush(flushed, nullptr, flush.RawPtr()) == STATUS_PENDING);
    KInvariant(flushStarted.try_acquire_for(std::chrono::seconds(5)));
    // A blocked durability barrier must not prevent same-file I/O from completing.
    KSynchronizer read;
    std::memset(data, 0, block);
    KInvariant(file->Transfer(File::eForeground, File::eRead, 0, data, block, read) == STATUS_PENDING);
    KInvariant(read.WaitForCompletion(5000) == STATUS_SUCCESS);
    auto bytes = static_cast<const std::byte*>(data);
    KInvariant(std::all_of(bytes, bytes + block, [](auto value) { return value == std::byte{0x25}; }));
    releaseFlush.release();
    KInvariant(flushed.WaitForCompletion(5000) == STATUS_DISK_FULL);
    KInvariant(SyncAwait(file->FlushAsync(nullptr, flush.RawPtr())) == STATUS_SUCCESS);

    std::vector<File::AllocatedRange> ranges;
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, 2 * count * block, ranges)) == STATUS_SUCCESS);
    KInvariant(ranges.size() == count);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(ranges[i].Offset == 2 * i * block && ranges[i].Length == block);
    }
    KInvariant(SyncAwait(file->TrimAsync(0, block)) == STATUS_SUCCESS);
    ranges.clear();
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, 3 * block, ranges)) == STATUS_SUCCESS);
    KInvariant(ranges.size() == 1 && ranges[0].Offset == 2 * block && ranges[0].Length == block);
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    KtlTestDirectory directory;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    CheckFailedOpen(allocator, directory);
    CheckDelayedFlush(allocator, directory);
    KtlSystem::Shutdown();
}
