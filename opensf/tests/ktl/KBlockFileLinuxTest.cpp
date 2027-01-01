#include <cerrno>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
#include "KtlTestDirectory.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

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
        expect(open(disposition) == STATUS_ACCESS_DENIED && !file && !fs::exists(path)) << fatal;
    }
    std::ofstream(path) << "unchanged";
    for (auto disposition : {File::eCreateAlways, File::eTruncateExisting})
    {
        expect(open(disposition) == STATUS_ACCESS_DENIED && !file && fs::file_size(path) == 9) << fatal;
    }
    denyRing = false;
    for (auto disposition : {File::eCreateAlways, File::eTruncateExisting, File::eOpenExisting})
    {
        failBinding = true;
        expect(open(disposition) == STATUS_UNEXPECTED_IO_ERROR && !file && fs::file_size(path) == 9) << fatal;
    }
    std::string contents;
    std::ifstream(path) >> contents;
    expect(contents == "unchanged") << fatal;
    expect(open(File::eCreateAlways) == STATUS_SUCCESS && file->QueryFileSize() == 0 && fs::file_size(path) == 0) << fatal;

    // Close before the barrier runs. The async file must still own its descriptor.
    delayedFlushError = 0;
    KSynchronizer flushed;
    expect(file->Flush(flushed) == STATUS_PENDING) << fatal;
    expect(flushStarted.try_acquire_for(std::chrono::seconds(5))) << fatal;
    file->Close();
    expect(file->SetSparseFile(true) == STATUS_INVALID_HANDLE) << fatal;
    releaseFlush.release();
    expect(flushed.WaitForCompletion(5000) == STATUS_SUCCESS) << fatal;
}

static void CheckDelayedFlush(KAllocator& allocator, const KtlTestDirectory& directory)
{
    File::SPtr file;
    expect(SyncAwait(File::CreateSparseFileAsync(directory.path("flush"), false, File::eCreateNew,
        file, nullptr, allocator)) == STATUS_SUCCESS) << fatal;
    constexpr std::uint32_t count = 48;
    expect(SyncAwait(file->SetFileSizeAsync(2 * count * block)) == STATUS_SUCCESS) << fatal;
    KIoBuffer::SPtr storage;
    void* data;
    expect(KIoBuffer::CreateSimple(block, storage, data, allocator) == STATUS_SUCCESS) << fatal;
    std::memset(data, 0x25, block);
    std::array<KSynchronizer, count> done;
    auto writesBeforeTransfers = blockingWrites.load();
    for (std::uint32_t i = 0; i < count; ++i)
    {
        expect(file->Transfer(File::eForeground, File::eWrite, 2 * i * block, data, block, done[i]) == STATUS_PENDING) << fatal;
    }
    for (auto& completion : done) { expect(completion.WaitForCompletion(5000) == STATUS_SUCCESS) << fatal; }
    expect(blockingWrites == writesBeforeTransfers) << fatal;

    File::FlushContext::SPtr flush;
    expect(file->AllocateFlush(flush) == STATUS_SUCCESS) << fatal;
    KSynchronizer flushed;
    delayedFlushError = ENOSPC;
    expect(file->Flush(flushed, nullptr, flush.RawPtr()) == STATUS_PENDING) << fatal;
    expect(flushStarted.try_acquire_for(std::chrono::seconds(5))) << fatal;
    // A blocked durability barrier must not prevent same-file I/O from completing.
    KSynchronizer read;
    std::memset(data, 0, block);
    expect(file->Transfer(File::eForeground, File::eRead, 0, data, block, read) == STATUS_PENDING) << fatal;
    expect(read.WaitForCompletion(5000) == STATUS_SUCCESS) << fatal;
    auto bytes = static_cast<const std::byte*>(data);
    expect(std::all_of(bytes, bytes + block, [](auto value) { return value == std::byte{0x25}; })) << fatal;
    releaseFlush.release();
    expect(flushed.WaitForCompletion(5000) == STATUS_DISK_FULL) << fatal;
    expect(SyncAwait(file->FlushAsync(nullptr, flush.RawPtr())) == STATUS_SUCCESS) << fatal;

    std::vector<File::AllocatedRange> ranges;
    expect(SyncAwait(file->QueryAllocationsAsync(0, 2 * count * block, ranges)) == STATUS_SUCCESS) << fatal;
    expect(ranges.size() == count) << fatal;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        expect(ranges[i].Offset == 2 * i * block && ranges[i].Length == block) << fatal;
    }
    expect(SyncAwait(file->TrimAsync(0, block)) == STATUS_SUCCESS) << fatal;
    ranges.clear();
    expect(SyncAwait(file->QueryAllocationsAsync(0, 3 * block, ranges)) == STATUS_SUCCESS) << fatal;
    expect(ranges.size() == 1 && ranges[0].Offset == 2 * block && ranges[0].Length == block) << fatal;
}

namespace
{
    const boost::ut::suite<"KBlockFileLinux"> tests = []
    {
        using boost::ut::operator""_test;
        "KBlockFileLinux/FailedOpen"_test = [] { CheckFailedOpen(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFileLinux/DelayedFlush"_test = [] { CheckDelayedFlush(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
    };
}
