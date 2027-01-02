#include "KtlTestDirectory.h"

import std;
import boost.ut;
import opensf.ktl.blockdevice;

using boost::ut::expect;
using boost::ut::fatal;

void CheckFileStream(std::wstring_view path);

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
    for (std::size_t i = 0; i < files.size(); ++i)
    {
        auto name = directory.path(std::to_string(i));
        expect(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
            files[i], nullptr, allocator)) == ktl::status::success) << fatal;
        expect(SyncAwait(files[i]->SetFileSizeAsync(count * block)) == ktl::status::success) << fatal;
    }

    KIoBuffer::SPtr storage;
    void* data;
    expect(ktl::status::succeeded(KIoBuffer::CreateSimple(count * block, storage, data, allocator))) << fatal;
    auto bytes = static_cast<std::byte*>(data);
    std::array<KSynchronizer, count> done;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        // Leave gaps in each file so the block layer cannot merge adjacent requests.
        std::memset(bytes + i * block, i + 1, block);
        expect(files[i % 2]->Transfer(File::eForeground, File::eWrite, i * block,
            bytes + i * block, block, done[i]) == ktl::status::pending) << fatal;
    }
    for (auto& completion : done) { expect(completion.WaitForCompletion() == ktl::status::success) << fatal; }
    std::memset(bytes, 0, count * block);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        expect(files[i % 2]->Transfer(File::eForeground, File::eRead, i * block,
            bytes + i * block, block, done[i]) == ktl::status::pending) << fatal;
    }
    for (std::uint32_t i = 0; i < count; ++i)
    {
        expect(done[i].WaitForCompletion() == ktl::status::success) << fatal;
        expect(std::all_of(bytes + i * block, bytes + (i + 1) * block,
            [i](auto byte) { return byte == static_cast<std::byte>(i + 1); })) << fatal;
    }
}

static void CheckPacketReuse(KAllocator& allocator, const KtlTestDirectory& directory)
{
    // One packet must be recycled to finish a transfer larger than 1 MiB.
    auto name = directory.path("reuse");
    File::SPtr file;
    expect(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, nullptr, allocator)) == ktl::status::success) << fatal;
    constexpr std::uint32_t size = 1024 * 1024 + block;
    expect(SyncAwait(file->SetFileSizeAsync(2 * size)) == ktl::status::success) << fatal;
    KIoBuffer::SPtr storage;
    void* data;
    expect(KIoBuffer::CreateSimple(size, storage, data, allocator) == ktl::status::success) << fatal;
    std::memset(data, 0x3a, size);
    expect(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, data, size)) == ktl::status::success) << fatal;
    expect(SyncAwait(file->FlushAsync()) == ktl::status::success) << fatal;

    struct CopyCompletion : KSynchronizer
    {
        bool onSystemPool = false;
        void OnCompletion(KAsyncContextBase*, KAsyncContextBase&) override
        {
            onSystemPool = KtlSystem::GetDefaultKtlSystem().DefaultSystemThreadPool().IsCurrentThreadOwned();
        }
    } copied;
    std::memset(data, 0, size);
    expect(file->Copy(File::eForeground, 0, size, data, size, copied) == ktl::status::pending) << fatal;
    expect(copied.WaitForCompletion(5000) == ktl::status::success && copied.onSystemPool) << fatal;
    std::memset(data, 0, size);
    expect(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead,
        size, data, size)) == ktl::status::success) << fatal;
    auto bytes = static_cast<std::byte*>(data);
    expect(std::all_of(bytes, bytes + size, [](auto byte) { return byte == std::byte{0x3a}; })) << fatal;
    expect(file->SetSparseFile(true) == ktl::status::success) << fatal;
    std::memset(data, 0, block);
    expect(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead,
        0, data, block)) == ktl::status::success) << fatal;
    expect(std::all_of(bytes, bytes + block, [](auto byte) { return byte == std::byte{0x3a}; })) << fatal;
    file->Close();
}

static void CheckSplitTransfer(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("split");
    File::SPtr file;
    expect(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        2, file, nullptr, allocator)) == ktl::status::success) << fatal;
    constexpr std::uint32_t packet = 1024 * 1024;
    expect(SyncAwait(file->SetFileSizeAsync(packet)) == ktl::status::success) << fatal;

    // The second element straddles two concurrently submitted packets.
    KIoBuffer::SPtr buffers;
    void* first;
    void* second;
    expect(KIoBuffer::CreateSimple(packet - block, buffers, first, allocator) == ktl::status::success) << fatal;
    KIoBufferElement::SPtr tail;
    expect(KIoBufferElement::CreateNew(3 * block, tail, second, allocator) == ktl::status::success) << fatal;
    buffers->AddIoBufferElement(*tail);
    File::TransferContext::SPtr context;
    expect(file->AllocateTransfer(context) == ktl::status::success) << fatal;
    auto transfer = [&](File::TransferType type) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type,
            0, *buffers, nullptr, context.RawPtr()));
    };
    // Hold the copy in the queue, then reuse its context for coroutine reads and writes.
    file->SetBackgroundQueueLength(0);
    KSynchronizer cancelled;
    expect(file->Copy(File::eBackground, File::eLow, 0, block, first, block, cancelled,
        nullptr, context.RawPtr()) == ktl::status::pending) << fatal;
    expect(context->Cancel()) << fatal;
    expect(cancelled.WaitForCompletion(5000) == ktl::status::cancelled) << fatal;

    // Empty requests must complete without occupying the head of the queue.
    KIoBuffer::SPtr empty;
    expect(KIoBuffer::CreateEmpty(empty, allocator) == ktl::status::success) << fatal;
    KSynchronizer rejected;
    expect(file->Transfer(File::eForeground, File::eRead, 0, *empty, rejected) == ktl::status::pending) << fatal;
    expect(rejected.WaitForCompletion(5000) == ktl::status::invalid_parameter) << fatal;
    expect(file->Transfer(File::eForeground, File::eRead, 0, first, 0, rejected) == ktl::status::pending) << fatal;
    expect(rejected.WaitForCompletion(5000) == ktl::status::invalid_parameter) << fatal;

    // Only the second packet starts at EOF. Reuse the context after the failure.
    expect(transfer(File::eRead) == ktl::status::internal_error) << fatal;
    expect(SyncAwait(file->SetFileSizeAsync(buffers->QuerySize())) == ktl::status::success) << fatal;
    std::memset(first, 0x11, packet - block);
    std::memset(second, 0x22, 3 * block);
    expect(transfer(File::eWrite) == ktl::status::success) << fatal;
    std::memset(second, 0, 3 * block);
    expect(transfer(File::eRead) == ktl::status::success) << fatal;
    auto bytes = static_cast<std::byte*>(second);
    expect(std::all_of(bytes, bytes + 3 * block, [](auto byte) { return byte == std::byte{0x22}; })) << fatal;
    file->Close();
    expect(transfer(File::eRead) == ktl::status::invalid_handle) << fatal;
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
    expect(open(File::eCreateNew, File::eAvoidUseFileSystem) == ktl::status::not_supported && !fs::exists(path)) << fatal;
    expect(open(File::eTruncateExisting) == ktl::status::object_name_not_found && !fs::exists(path)) << fatal;
    KSynchronizer sync;
    auto temporary = name + L"-unused";
    expect(File::Create(std::wstring_view(temporary).substr(0, name.size()), true, File::eCreateNew,
        File::eAlwaysUseFileSystem, file, sync, nullptr, allocator) == ktl::status::pending) << fatal;
    temporary.assign(temporary.size(), L'?');
    expect(sync.WaitForCompletion() == ktl::status::success && file->IsWriteThrough()) << fatal;
    expect(std::wstring_view(file->GetFileName()) == name) << fatal;
    fs::rename(path, renamed);
    expect(SyncAwait(file->SetFileSizeAsync(2 * block)) == ktl::status::success) << fatal;
    expect(fs::file_size(renamed) == 2 * block && !fs::exists(path)) << fatal;
    expect(SyncAwait(file->SetEndOfFileAsync(block + 3)) == ktl::status::success) << fatal;
    expect(SyncAwait(file->SetEndOfFileAsync(-1)) == ktl::status::invalid_parameter) << fatal;
    std::int64_t eof;
    expect(SyncAwait(file->GetEndOfFileAsync(eof)) == ktl::status::success && eof == block + 3) << fatal;
    expect(SyncAwait(file->FlushAsync()) == ktl::status::success) << fatal;
    file->Close();
    file->Close();
    expect(SyncAwait(file->GetEndOfFileAsync(eof)) == ktl::status::invalid_handle && eof == block + 3) << fatal;
    expect(SyncAwait(file->SetEndOfFileAsync(0)) == ktl::status::invalid_handle) << fatal;
    expect(SyncAwait(file->FlushAsync()) == ktl::status::invalid_handle) << fatal;
    file.Reset();

    auto invalid = name;
    invalid.append(L"\0tail", 5);
    expect(SyncAwait(File::CreateAsync(invalid, false, File::eCreateNew, file, nullptr, allocator))
        == ktl::status::object_path_invalid && !fs::exists(path)) << fatal;
    fs::rename(renamed, path);
    expect(open(File::eTruncateExisting, File::eAvoidUseFileSystem) == ktl::status::not_supported) << fatal;
    expect(open(File::eCreateNew) == ktl::status::object_name_collision) << fatal;
    expect(open(File::eTruncateExisting, File::eReadOnly) == ktl::status::access_denied) << fatal;
    expect(fs::file_size(path) == block + 3) << fatal;
    expect(open(File::eOpenExisting, static_cast<File::CreateOptions>(File::eReadOnly | File::eAlwaysUseFileSystem))
        == ktl::status::success) << fatal;
    expect(file->QueryFileSize() == 2 * block) << fatal;
    expect(SyncAwait(file->SetFileSizeAsync(block)) == ktl::status::access_denied) << fatal;
    expect(SyncAwait(file->FlushAsync()) == ktl::status::access_denied) << fatal;
    File::TransferContext::SPtr context;
    expect(file->AllocateTransfer(context) == ktl::status::success) << fatal;
    KIoBuffer::SPtr storage;
    void* data;
    expect(KIoBuffer::CreateSimple(block, storage, data, allocator) == ktl::status::success) << fatal;
    expect(file->Transfer(File::eForeground, File::eRead, 0, *storage, sync, nullptr,
        context.RawPtr()) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, data, block, nullptr, context.RawPtr())) == ktl::status::invalid_handle) << fatal;
    expect(context->Status() == ktl::status::invalid_handle) << fatal;
    expect(SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eWrite,
        0, *storage, nullptr, context.RawPtr())) == ktl::status::access_denied) << fatal;
    expect(file->Transfer(File::eForeground, File::eWrite, 0, data, block, sync) == ktl::status::access_denied) << fatal;
    expect(file->Copy(File::eForeground, block, 0, *storage, sync, nullptr,
        context.RawPtr()) == ktl::status::access_denied) << fatal;
    expect(context->Status() == ktl::status::invalid_handle) << fatal;
    context.Reset();
    file.Reset();
    expect(open(File::eTruncateExisting) == ktl::status::success && fs::file_size(path) == 0) << fatal;

    file->Close();
    expect(file->SetSparseFile(true) == ktl::status::invalid_handle) << fatal;
}

static void CheckCreateAndPriorityHints(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("create");
    auto name = directory.path("create");
    File::SPtr file;
    KSynchronizer done;
    expect(File::CreateSparseFile(name, true, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, done, nullptr, allocator, KTL_TAG_TEST) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(file->IsSparseFile() && file->IsWriteThrough() && file->GetThisAllocationTag() == KTL_TAG_TEST) << fatal;
    expect(SyncAwait(file->SetFileSizeAsync(block)) == ktl::status::success) << fatal;

    // A rejected open must not truncate the path or replace a live output handle.
    auto original = file.RawPtr();
    expect(File::Create(name, false, File::eTruncateExisting, File::eAlwaysUseFileSystem,
        0, file, done, nullptr, allocator) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::invalid_parameter) << fatal;
    expect(file.RawPtr() == original && fs::file_size(path) == block) << fatal;
    expect(SyncAwait(File::CreateSparseFileAsync(name, false, File::eTruncateExisting,
        File::eAlwaysUseFileSystem, File::DefaultQueueDepth + 1, file, nullptr, allocator)) == ktl::status::invalid_parameter) << fatal;
    expect(file.RawPtr() == original && fs::file_size(path) == block) << fatal;

    // The filesystem selection takes precedence over the legacy raw-device flag.
    File::SPtr other;
    auto both = static_cast<File::CreateOptions>(File::eAlwaysUseFileSystem | File::eAvoidUseFileSystem);
    expect(SyncAwait(File::CreateAsync(name, false, File::eOpenExisting, both, 1,
        other, nullptr, allocator)) == ktl::status::success) << fatal;
    other.Reset();
    expect(SyncAwait(File::CreateSparseFileAsync(name, false, File::eOpenExisting, File::eAvoidUseFileSystem,
        1, other, nullptr, allocator)) == ktl::status::success && other->IsSparseFile()) << fatal;

    File::SetSystemIoPriorityHintContext::SPtr hint;
    expect(file->AllocateSetSystemIoPriorityHint(hint) == ktl::status::success) << fatal;
    for (auto priority : {File::eLow, File::eHigh})
    {
        expect(file->SetSystemIoPriorityHint(priority, done, nullptr, hint.RawPtr()) == ktl::status::pending) << fatal;
        expect(done.WaitForCompletion(5000) == ktl::status::not_supported) << fatal;
        expect(file->GetSystemIoPriorityHint() == File::eNotDefined) << fatal;
    }
}

static void CheckNonSparseGrowth(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("growth");
    File::SPtr file;
    expect(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, File::eAlwaysUseFileSystem,
        1, file, nullptr, allocator)) == ktl::status::success) << fatal;
    expect(SyncAwait(file->SetFileSizeAsync(block)) == ktl::status::success) << fatal;
    // Metadata EOF may be ahead of the logical size. Growth must initialize
    // that range too, including the tail beyond a full zero-fill chunk.
    constexpr std::uint32_t end = 1024 * 1024 + 2 * block;
    expect(SyncAwait(file->SetEndOfFileAsync(end)) == ktl::status::success) << fatal;
    KIoBuffer::SPtr buffer;
    void* data;
    expect(KIoBuffer::CreateSimple(block, buffer, data, allocator) == ktl::status::success) << fatal;
    auto transfer = [&](File::TransferType type, std::uint32_t offset) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type, offset, data, block));
    };
    std::memset(data, 0x4a, block);
    for (auto offset : {0u, block, end - block}) { expect(transfer(File::eWrite, offset) == ktl::status::success) << fatal; }
    expect(SyncAwait(file->SetFileSizeAsync(end)) == ktl::status::success) << fatal;
    for (auto offset : {0u, block, end - block})
    {
        std::memset(data, 0xff, block);
        expect(transfer(File::eRead, offset) == ktl::status::success) << fatal;
        auto expected = offset ? std::byte{} : std::byte{0x4a};
        auto bytes = static_cast<std::byte*>(data);
        expect(std::all_of(bytes, bytes + block, [expected](auto value) { return value == expected; })) << fatal;
    }
}

static void CheckEndOfFileReuse(KAllocator& allocator, const KtlTestDirectory& directory)
{
    File::SPtr first, second;
    expect(SyncAwait(File::CreateAsync(directory.path("eof-first"), false,
        File::eCreateNew, first, nullptr, allocator)) == ktl::status::success) << fatal;
    expect(SyncAwait(File::CreateAsync(directory.path("eof-second"), false,
        File::eCreateNew, second, nullptr, allocator)) == ktl::status::success) << fatal;
    KSynchronizer done;
    expect(first->SetFileSize(block, done) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success && first->QueryFileSize() == block) << fatal;

    File::EndOfFileContext::SPtr context;
    expect(first->AllocateEndOfFileContext(context) == ktl::status::success) << fatal;
    std::int64_t original = -1;
    expect(first->GetEndOfFile(original, done, nullptr, context.RawPtr()) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success && original == block) << fatal;

    // The receiver of each call, not the allocator of the context, selects the file.
    expect(SyncAwait(second->SetEndOfFileAsync(17, nullptr, context.RawPtr())) == ktl::status::success) << fatal;
    std::int64_t current = -1;
    expect(SyncAwait(second->GetEndOfFileAsync(current, nullptr, context.RawPtr())) == ktl::status::success) << fatal;
    expect(current == 17 && original == block) << fatal;
    expect(SyncAwait(first->GetEndOfFileAsync(current, nullptr, context.RawPtr())) == ktl::status::success) << fatal;
    expect(current == block) << fatal;
    expect(second->SetEndOfFile(23, done, nullptr, context.RawPtr()) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(fs::file_size(directory.file("eof-first")) == block && fs::file_size(directory.file("eof-second")) == 23) << fatal;
}

static void CheckFragmentedFile(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("fragmented");
    File::SPtr file;
    expect(SyncAwait(File::CreateAsync(name, false, File::eCreateNew, file, nullptr, allocator)) == ktl::status::success) << fatal;
    constexpr std::uint32_t count = 35;
    constexpr std::uint32_t size = 2 * sparseUnit * count;
    expect(SyncAwait(file->SetFileSizeAsync(size)) == ktl::status::success) << fatal;
    KIoBuffer::SPtr storage;
    void* data;
    expect(KIoBuffer::CreateSimple(block, storage, data, allocator) == ktl::status::success) << fatal;
    auto read = [&](std::uint64_t offset) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, File::eRead, offset, data, block));
    };
    expect(read(size) == ktl::status::internal_error) << fatal;
    std::memset(data, 0xff, block);
    expect(read(size - block) == ktl::status::success) << fatal;
    auto bytes = static_cast<std::byte*>(data);
    expect(std::all_of(bytes, bytes + block, [](auto b) { return b == std::byte{}; })) << fatal;
    File::TrimContext::SPtr trim;
    File::QueryAllocationsContext::SPtr query;
    expect(file->AllocateTrim(trim) == ktl::status::not_supported) << fatal;
    expect(file->AllocateQueryAllocations(query) == ktl::status::not_supported) << fatal;
    expect(file->SetSparseFile(true) == ktl::status::success) << fatal;
    expect(file->IsSparseFile()) << fatal;
    expect(file->AllocateTrim(trim) == ktl::status::success) << fatal;
    expect(file->AllocateQueryAllocations(query) == ktl::status::success) << fatal;
    KSynchronizer done;
    expect(file->Trim(block, block, done, nullptr, trim.RawPtr()) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::invalid_parameter) << fatal;
    for (std::uint32_t offset = sparseUnit; offset < size; offset += 2 * sparseUnit)
    {
        expect(SyncAwait(file->TrimAsync(offset, offset + sparseUnit, nullptr, trim.RawPtr())) == ktl::status::success) << fatal;
    }
    std::vector<File::AllocatedRange> prefix;
    expect(file->QueryAllocations(0, block, prefix, done, nullptr, query.RawPtr()) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success && prefix.size() == 1) << fatal;
    std::vector<File::AllocatedRange> ranges;
    expect(SyncAwait(file->QueryAllocationsAsync(0, size, ranges, nullptr, query.RawPtr())) == ktl::status::success) << fatal;
    expect(ranges.size() == count && prefix.size() == 1) << fatal;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        expect(ranges[i].Offset == 2 * sparseUnit * i && ranges[i].Length == sparseUnit) << fatal;
    }
    file->Close();
    expect(read(0) == ktl::status::invalid_handle) << fatal;
}

static void CheckDiskBlockDevice(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto name = directory.path("device");
    KGuid id;
    id.CreateNew();
    KBlockDevice::SPtr device;
    KSynchronizer done;
    auto mount = [&](bool create) {
        expect(KBlockDevice::CreateDiskBlockDevice(id, create ? 3 * block : 0, true, create, name,
            device, done, nullptr, allocator, KTL_TAG_TEST, true) == ktl::status::pending) << fatal;
        expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
        KBlockDevice::DeviceAttributes attributes;
        device->QueryDeviceAttributes(attributes);
        expect(attributes.DeviceId == id && attributes.DeviceSize == 3 * block) << fatal;
        expect(attributes.IsPersistent && attributes.IsWriteThrough) << fatal;
    };
    mount(true);
    KIoBuffer::SPtr data, result;
    void* bytes;
    expect(KIoBuffer::CreateSimple(block, data, bytes, allocator) == ktl::status::success) << fatal;
    {
        KAsyncContextBase::SPtr read, write, flush;
        expect(device->AllocateReadContext(read) == ktl::status::success) << fatal;
        expect(device->AllocateWriteContext(write) == ktl::status::success) << fatal;
        expect(device->AllocateFlushContext(flush) == ktl::status::success) << fatal;
        for (auto value : {0x35, 0x71})
        {
            std::memset(bytes, value, block);
            expect(device->Write(File::eForeground, File::eNormal, 2 * block, *data, done, nullptr, write) == ktl::status::pending) << fatal;
            expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
            expect(device->Read(2 * block, block, result, done, nullptr, read) == ktl::status::pending) << fatal;
            expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
            expect(result->QueryNumberOfIoBufferElements() == 1) << fatal;
            expect(std::memcmp(result->First()->GetBuffer(), bytes, block) == 0) << fatal;
        }
        expect(device->Flush(done, nullptr, flush) == ktl::status::pending) << fatal;
        expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    }
    device->Close();
    device.Reset();
    mount(false);

    KAsyncContextBase::SPtr split;
    expect(ktl::status::succeeded(device->AllocateNonContiguousReadContext(split))) << fatal;
    expect(device->Read(3 * block, block, result, done) == ktl::status::invalid_parameter) << fatal;
    constexpr auto lastBlock = std::numeric_limits<std::uint64_t>::max() - block + 1;
    expect(device->Read(lastBlock, block, result, done) == ktl::status::invalid_parameter) << fatal;
    expect(device->ReadNonContiguous(0, 3 * block, 0, result, done) == ktl::status::invalid_parameter) << fatal;
    KArray<KAsyncContextBase::SPtr> noReadOps;
    expect(device->ReadNonContiguous(0, 3 * block, 2 * block, result, done, nullptr, split, &noReadOps)
        == ktl::status::invalid_parameter) << fatal;
    expect(device->ReadNonContiguous(0, 3 * block, 2 * block, result, done, nullptr, split) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(result->QuerySize() == 3 * block && result->QueryNumberOfIoBufferElements() == 2) << fatal;
    auto first = result->First();
    auto last = result->Next(*first);
    expect(first->QuerySize() == 2 * block && last->QuerySize() == block) << fatal;
    expect(std::memcmp(last->GetBuffer(), bytes, block) == 0) << fatal;

    KAsyncContextBase::SPtr trim;
    expect(device->AllocateTrimContext(trim) == ktl::status::success) << fatal;
    expect(device->Trim(2 * block, 3 * block, done, nullptr, trim) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(device->Read(2 * block, block, result, done) == ktl::status::pending) << fatal;
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    std::memset(bytes, 0, block);
    expect(std::memcmp(result->First()->GetBuffer(), bytes, block) == 0) << fatal;
    device->Close();
}

static void CheckSparseTransfers(KAllocator& allocator, const KtlTestDirectory& directory)
{
    auto path = directory.file("sparse");
    auto name = directory.path("sparse");
    File::SPtr file;
    expect(SyncAwait(File::CreateSparseFileAsync(name, false, File::eCreateNew, file, nullptr, allocator))
        == ktl::status::success) << fatal;
    expect(SyncAwait(file->SetFileSizeAsync(4 * sparseUnit)) == ktl::status::success) << fatal;
    KIoBuffer::SPtr buffers;
    void* first;
    void* second;
    expect(ktl::status::succeeded(KIoBuffer::CreateSimple(sparseUnit, buffers, first, allocator))) << fatal;
    KIoBufferElement::SPtr element;
    expect(ktl::status::succeeded(KIoBufferElement::CreateNew(sparseUnit, element, second, allocator))) << fatal;
    buffers->AddIoBufferElement(*element);
    std::memset(first, 0x25, sparseUnit);
    std::memset(second, 0x42, sparseUnit);
    auto transfer = [&](File::TransferType type) {
        return SyncAwait(file->TransferAsync(File::eForeground, File::eNotDefined, type, 0, *buffers));
    };
    expect(transfer(File::eWrite) == ktl::status::success) << fatal;
    File::FlushContext::SPtr flush;
    expect(file->AllocateFlush(flush) == ktl::status::success) << fatal;
    expect(SyncAwait(file->FlushAsync(nullptr, flush.RawPtr())) == ktl::status::success) << fatal;
    std::memset(first, 0, sparseUnit);
    std::memset(second, 0, sparseUnit);
    expect(transfer(File::eRead) == ktl::status::success) << fatal;
    auto filled = [](void* buffer, unsigned char value) {
        auto bytes = static_cast<std::byte*>(buffer);
        return std::all_of(bytes, bytes + sparseUnit, [value](auto byte) { return byte == std::byte{value}; });
    };
    expect(filled(first, 0x25) && filled(second, 0x42)) << fatal;

    KSynchronizer sync;
    expect(file->Copy(File::eForeground, sparseUnit, 3 * sparseUnit, first, sparseUnit, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion() == ktl::status::success) << fatal;
    expect(SyncAwait(file->TrimAsync(sparseUnit, 3 * sparseUnit)) == ktl::status::success) << fatal;
    expect(fs::file_size(path) == 4 * sparseUnit) << fatal;
    std::vector<File::AllocatedRange> ranges;
    expect(SyncAwait(file->QueryAllocationsAsync(0, 4 * sparseUnit, ranges)) == ktl::status::success) << fatal;
    expect(ranges.size() == 2) << fatal;
    expect(ranges[0].Offset == 0 && ranges[0].Length == sparseUnit) << fatal;
    expect(ranges[1].Offset == 3 * sparseUnit && ranges[1].Length == sparseUnit) << fatal;
    expect(transfer(File::eRead) == ktl::status::success && filled(first, 0x25) && filled(second, 0)) << fatal;

    File::NoScatterGather = true;
    file->SetBackgroundQueueLength(1);
    expect(file->Copy(File::eBackground, 2 * sparseUnit, 0, *buffers, sync) == ktl::status::pending) << fatal;
    expect(sync.WaitForCompletion(5000) == ktl::status::success) << fatal;
    File::NoScatterGather = false;
    std::memset(first, 0xff, sparseUnit);
    std::memset(second, 0xff, sparseUnit);
    expect(transfer(File::eRead) == ktl::status::success && filled(first, 0) && filled(second, 0x42)) << fatal;
}

namespace
{
    const boost::ut::suite<"KBlockFile"> tests = []
    {
        using boost::ut::operator""_test;
        "KBlockFile/ConcurrentFileTransfers"_test = [] { CheckConcurrentFileTransfers(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/PacketReuse"_test = [] { CheckPacketReuse(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/SplitTransfer"_test = [] { CheckSplitTransfer(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/OpenAndResize"_test = [] { CheckOpenAndResize(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/CreateAndPriorityHints"_test = [] { CheckCreateAndPriorityHints(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/NonSparseGrowth"_test = [] { CheckNonSparseGrowth(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/EndOfFileReuse"_test = [] { CheckEndOfFileReuse(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/FragmentedFile"_test = [] { CheckFragmentedFile(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/DiskBlockDevice"_test = [] { CheckDiskBlockDevice(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
        "KBlockFile/FileStream"_test = [] { CheckFileStream(KtlTestDirectory{}.path("stream")); };
        "KBlockFile/SparseTransfers"_test = [] { CheckSparseTransfers(KtlSystem::GlobalNonPagedAllocator(), KtlTestDirectory{}); };
    };
}
