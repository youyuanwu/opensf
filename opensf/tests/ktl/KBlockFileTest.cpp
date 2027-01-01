#include <cstring>
#include "KtlTestDirectory.h"

import std;

namespace fs = std::filesystem;
using File = KBlockFile;
using ktl::SyncAwait;
constexpr std::uint32_t block = File::BlockSize;
// NTFS can retain an entire 64 KiB allocation unit for a partial trim.
constexpr std::uint32_t sparseUnit = 64 * 1024;

static void CheckConcurrentFileTransfers(KAllocator& allocator, const KtlTestDirectory& directory)
{
    constexpr std::uint32_t count = 48;
    std::array<File::SPtr, 2> files;
    for (size_t i = 0; i < files.size(); ++i)
    {
        auto name = directory.path(std::to_string(i));
        KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
            files[i], nullptr, allocator)) == STATUS_SUCCESS);
        KInvariant(SyncAwait(files[i]->SetFileSizeAsync(count * block)) == STATUS_SUCCESS);
    }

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

static void CheckPacketReuse(KAllocator& allocator, const KtlTestDirectory& directory)
{
    // One packet must be recycled to finish a transfer larger than 1 MiB.
    auto name = directory.path("reuse");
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

static void CheckSplitTransfer(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("split");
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

static void CheckOpenAndResize(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("data");
    auto renamed = directory.file("renamed");
    auto name = directory.path("data");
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

    file->Close();
    KInvariant(file->SetSparseFile(true) == STATUS_INVALID_HANDLE);
}

static void CheckCreateAndPriorityHints(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("create");
    auto name = directory.path("create");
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

static void CheckNonSparseGrowth(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("growth");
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

static void CheckEndOfFileReuse(KAllocator& allocator, const KtlTestDirectory& directory)
{
    File::SPtr first, second;
    KInvariant(SyncAwait(File::CreateAsync(directory.path("eof-first"), false,
        File::eCreateNew, first, nullptr, allocator)) == STATUS_SUCCESS);
    KInvariant(SyncAwait(File::CreateAsync(directory.path("eof-second"), false,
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
    KInvariant(fs::file_size(directory.file("eof-first")) == block && fs::file_size(directory.file("eof-second")) == 23);
}

static void CheckFragmentedFile(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("fragmented");
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, file, nullptr, allocator)) == STATUS_SUCCESS);
    constexpr std::uint32_t count = 35;
    constexpr std::uint32_t size = 2 * sparseUnit * count;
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
    for (std::uint32_t offset = sparseUnit; offset < size; offset += 2 * sparseUnit)
    {
        KInvariant(SyncAwait(file->TrimAsync(offset, offset + sparseUnit, nullptr, trim.RawPtr())) == STATUS_SUCCESS);
    }
    std::vector<File::AllocatedRange> prefix;
    KInvariant(file->QueryAllocations(0, block, prefix, done, nullptr, query.RawPtr()) == STATUS_PENDING);
    KInvariant(done.WaitForCompletion(5000) == STATUS_SUCCESS && prefix.size() == 1);
    std::vector<File::AllocatedRange> ranges;
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, size, ranges, nullptr, query.RawPtr())) == STATUS_SUCCESS);
    KInvariant(ranges.size() == count && prefix.size() == 1);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        KInvariant(ranges[i].Offset == 2 * sparseUnit * i && ranges[i].Length == sparseUnit);
    }
    file->Close();
    KInvariant(read(0) == STATUS_INVALID_HANDLE);
}

static void CheckDiskBlockDevice(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("device");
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

static void CheckSparseTransfers(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("sparse");
    auto name = directory.path("sparse");
    File::SPtr file;
    KInvariant(SyncAwait(File::CreateSparseFileAsync(name, false, File::eCreateNew, file, nullptr, allocator))
        == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->SetFileSizeAsync(4 * sparseUnit)) == STATUS_SUCCESS);
    KIoBuffer::SPtr buffers;
    void* first;
    void* second;
    KInvariant(ktl::status::succeeded(KIoBuffer::CreateSimple(sparseUnit, buffers, first, allocator)));
    KIoBufferElement::SPtr element;
    KInvariant(ktl::status::succeeded(KIoBufferElement::CreateNew(sparseUnit, element, second, allocator)));
    buffers->AddIoBufferElement(*element);
    std::memset(first, 0x25, sparseUnit);
    std::memset(second, 0x42, sparseUnit);
    auto transfer = [&](File::TransferType type) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type, 0, *buffers));
    };
    KInvariant(transfer(File::eWrite) == STATUS_SUCCESS);
    File::FlushContext::SPtr flush;
    KInvariant(file->AllocateFlush(flush) == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->FlushAsync(nullptr, flush.RawPtr())) == STATUS_SUCCESS);
    std::memset(first, 0, sparseUnit);
    std::memset(second, 0, sparseUnit);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS);
    auto filled = [](void* buffer, unsigned char value) {
        auto bytes = static_cast<std::byte*>(buffer);
        return std::all_of(bytes, bytes + sparseUnit, [value](auto byte) { return byte == std::byte{value}; });
    };
    KInvariant(filled(first, 0x25) && filled(second, 0x42));

    KSynchronizer sync;
    KInvariant(file->Copy(File::eForeground, sparseUnit, 3 * sparseUnit, first, sparseUnit, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(SyncAwait(file->TrimAsync(sparseUnit, 3 * sparseUnit)) == STATUS_SUCCESS);
    KInvariant(fs::file_size(path) == 4 * sparseUnit);
    std::vector<File::AllocatedRange> ranges;
    KInvariant(SyncAwait(file->QueryAllocationsAsync(0, 4 * sparseUnit, ranges)) == STATUS_SUCCESS);
    KInvariant(ranges.size() == 2);
    KInvariant(ranges[0].Offset == 0 && ranges[0].Length == sparseUnit);
    KInvariant(ranges[1].Offset == 3 * sparseUnit && ranges[1].Length == sparseUnit);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS && filled(first, 0x25) && filled(second, 0));

    File::NoScatterGather = true;
    file->SetBackgroundQueueLength(1);
    KInvariant(file->Copy(File::eBackground, 2 * sparseUnit, 0, *buffers, sync) == STATUS_PENDING);
    KInvariant(sync.WaitForCompletion(5000) == STATUS_SUCCESS);
    File::NoScatterGather = false;
    std::memset(first, 0xff, sparseUnit);
    std::memset(second, 0xff, sparseUnit);
    KInvariant(transfer(File::eRead) == STATUS_SUCCESS && filled(first, 0) && filled(second, 0x42));
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    KtlTestDirectory directory;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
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
