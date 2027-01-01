#include <KtlPhysicalLog.h>
#include <InternalKtlLogger.h>
#include "KtlTestDirectory.h"

import std;

static_assert(sizeof(RvdLogRecordHeader) == 128 && offsetof(RvdLogRecordHeader, LogId) == 32 &&
              offsetof(RvdLogRecordHeader, ThisBlockChecksum) == 120);
static_assert(sizeof(RvdLogUserRecordHeader) == 168);
static_assert(sizeof(AsnLsnMappingEntry) == 32 && offsetof(AsnLsnMappingEntry, RecordLsn) == 16);
static_assert(sizeof(RvdLogLsnEntry) == 16 && offsetof(RvdLogLsnEntry, HeaderAndMetaDataSize) == 8);

static void CheckSequenceNumbers()
{
    RvdLogAsn asn;
    RvdLogLsn lsn;
    KInvariant(std::bit_cast<std::uint64_t>(asn) == 0 && std::bit_cast<std::int64_t>(lsn) == -1);
    KInvariant(!lsn.SetIfLarger(-2) && lsn.SetIfLarger(0));
    KInvariant(!lsn.SetIfLarger(0) && (lsn += 0) == RvdLogLsn::Min());
    RvdLogAsn high(std::uint64_t{1} << 63);
    KInvariant(asn.SetIfLarger(high) && !asn.SetIfLarger(INT64_MAX));
    KInvariant(std::bit_cast<std::uint64_t>(asn) == high.Get());

    constexpr unsigned workers = 4;
    constexpr unsigned iterations = 1000;
    std::latch ready(workers);
    std::atomic<unsigned> winners{};
    auto advance = [&] {
        ready.arrive_and_wait();
        for (unsigned i = 1; i <= iterations; ++i)
        {
            if (asn.SetIfLarger(high.Get() + i)) { ++winners; }
            lsn += 1;
        }
    };
    {
        std::array<std::jthread, workers> threads;
        for (auto& thread : threads) { thread = std::jthread(advance); }
    }
    KInvariant(winners == iterations && asn.Get() == high.Get() + iterations);
    KInvariant(lsn.Get() == workers * iterations);
}

static ktl::StatusCode VerifyRecord(std::byte const* metadata, std::uint32_t size, KIoBuffer::SPtr const& data)
{
    return size == 1 && metadata[0] == std::byte{42} && data && data->QuerySize() == 4096
        ? STATUS_SUCCESS : K_STATUS_LOG_STRUCTURE_FAULT;
}

static void CheckLogPath(KAllocator& allocator)
{
    RvdLogUserRecordHeader user;
    RvdLogUserStreamCheckPointRecordHeader checkpoint;
    KInvariant(user.UserMetaData == reinterpret_cast<std::byte*>(&user + 1));
    KInvariant(checkpoint.AsnLsnMappingArray == reinterpret_cast<AsnLsnMappingEntry*>(&checkpoint + 1));

    namespace fs = std::filesystem;
    KtlTestDirectory temporary;
    fs::path name = u8"log-\U0001f30d";
    auto file = temporary.file(name);
    auto path = temporary.path(name);
    KGuid guid;
    guid.CreateNew();
    RvdLogId id(guid);
    KSynchronizer active, done;
    RvdLogManager::SPtr manager;
    KInvariant(ktl::status::succeeded(RvdLogManager::Create(KTL_TAG_TEST, allocator, manager)));
    KInvariant(ktl::status::succeeded(manager->Activate(nullptr, active)));
    guid.CreateNew();
    RvdLogStreamId streamId(guid);
    guid.CreateNew();
    RvdLogStreamType streamType(guid);
    KInvariant(manager->RegisterVerificationCallback(streamType, VerifyRecord) == STATUS_SUCCESS);
    KInvariant(manager->RegisterVerificationCallback(streamType, VerifyRecord) == STATUS_OBJECT_NAME_EXISTS);
    RvdLog::SPtr log;
    auto checkAndClose = [&] {
        std::wstring type;
        KInvariant(ktl::status::succeeded(log->QueryLogType(type)) && type == L"123456789012345");
        KAsyncEvent closed;
        KAsyncEvent::WaitContext::SPtr wait;
        KInvariant(ktl::status::succeeded(closed.CreateWaitContext(KTL_TAG_TEST, allocator, wait)));
        KInvariant(ktl::status::succeeded(log->SetShutdownEvent(&closed)));
        log.Reset();
        wait->StartWaitUntilSet(nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
    };

    {
        RvdLogManager::AsyncCreateLog::SPtr create;
        KInvariant(ktl::status::succeeded(manager->CreateAsyncCreateLogContext(create)));
        for (auto invalid : {std::wstring{}, path + std::wstring(512, L'a'), path + std::wstring(1, L'\0')})
        {
            create->StartCreateLog(invalid, id, L"type", 32 * 1024 * 1024, 4, 1024 * 1024, log, nullptr, done);
            KInvariant(done.WaitForCompletion() == STATUS_OBJECT_PATH_INVALID && !log);
            create->Reuse();
        }
        auto source = path + L".unused";
        std::wstring type = L"12345678901234567890";
        create->StartCreateLog(std::wstring_view(source).substr(0, path.size()), id, type,
            32 * 1024 * 1024, 4, 1024 * 1024, RvdLogManager::AsyncCreateLog::FlagSparseFile,
            log, nullptr, done);
        source.clear();
        type.clear();
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS && fs::exists(file));
    }
    {
        RvdLog::AsyncCreateLogStreamContext::SPtr create;
        RvdLogStream::SPtr stream;
        KInvariant(ktl::status::succeeded(log->CreateAsyncCreateLogStreamContext(create)));
        create->StartCreateLogStream(streamId, streamType, stream, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
        RvdLogStream::AsyncWriteContext::SPtr write;
        KInvariant(ktl::status::succeeded(stream->CreateAsyncWriteContext(write)));
        KBuffer::SPtr metadata;
        KIoBuffer::SPtr data;
        void* bytes;
        KInvariant(ktl::status::succeeded(KBuffer::Create(1, metadata, allocator)));
        *static_cast<std::byte*>(metadata->GetBuffer()) = std::byte{42};
        KInvariant(ktl::status::succeeded(KIoBuffer::CreateSimple(4096, data, bytes, allocator)));
        std::memset(bytes, 0x5a, 4096);
        write->StartWrite(RvdLogAsn(7), 3, metadata, data, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
    }
    checkAndClose();
    {
        RvdLogManager::AsyncQueryLogId::SPtr query;
        KInvariant(ktl::status::succeeded(manager->CreateAsyncQueryLogIdContext(query)));
        RvdLogId found;
        query->StartQueryLogId(L"/rVdLoG/reserved.log", found, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_ACCESS_DENIED);
        query->Reuse();
        query->StartQueryLogId(path, found, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS && found.Get() == id.Get());
        RvdLogManager::AsyncOpenLog::SPtr open;
        KInvariant(ktl::status::succeeded(manager->CreateAsyncOpenLogContext(open)));
        open->StartOpenLog(path, log, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
    }
    {
        RvdLog::AsyncOpenLogStreamContext::SPtr open;
        RvdLogStream::SPtr stream;
        KInvariant(ktl::status::succeeded(log->CreateAsyncOpenLogStreamContext(open)));
        open->StartOpenLogStream(streamId, stream, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
        RvdLogStream::AsyncReadContext::SPtr read;
        KInvariant(ktl::status::succeeded(stream->CreateAsyncReadContext(read)));
        KBuffer::SPtr metadata;
        KIoBuffer::SPtr data;
        std::uint64_t version = 0;
        read->StartRead(RvdLogAsn(7), &version, metadata, data, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS && version == 3);
        KInvariant(ktl::status::succeeded(VerifyRecord(static_cast<std::byte*>(metadata->GetBuffer()), metadata->QuerySize(), data)));
        KInvariant(*static_cast<std::byte const*>(data->First()->GetBuffer()) == std::byte{0x5a});

        stream->Truncate(7, 7);
        stream->Truncate(6, 6);
        RvdLogAsn low, high, truncated;
        KInvariant(stream->QueryRecordRange(&low, &high, &truncated) == STATUS_SUCCESS);
        KInvariant(low.Get() == 7 && high == low && truncated == low);
    }
    checkAndClose();
    {
        RvdLogManager::AsyncDeleteLog::SPtr remove;
        KInvariant(ktl::status::succeeded(manager->CreateAsyncDeleteLogContext(remove)));
        remove->StartDeleteLog(path, nullptr, done);
        KInvariant(done.WaitForCompletion() == STATUS_SUCCESS && !fs::exists(file));
    }
    KInvariant(manager->UnRegisterVerificationCallback(streamType));
    KInvariant(!manager->QueryVerificationCallback(streamType));
    manager->Deactivate();
    KInvariant(ktl::status::succeeded(active.WaitForCompletion()));
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    CheckSequenceNumbers();
    CheckLogPath(KtlSystem::GlobalNonPagedAllocator());
    KtlSystem::Shutdown();
}
