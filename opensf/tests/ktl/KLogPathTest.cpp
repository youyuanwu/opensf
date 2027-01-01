#include <cstddef>
#include <cstdint>
#include <KtlPhysicalLog.h>
#include <InternalKtlLogger.h>
#include "KtlTestDirectory.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

static_assert(sizeof(RvdLogRecordHeader) == 128 && offsetof(RvdLogRecordHeader, LogId) == 32 &&
              offsetof(RvdLogRecordHeader, ThisBlockChecksum) == 120);
static_assert(sizeof(RvdLogUserRecordHeader) == 168);
static_assert(sizeof(AsnLsnMappingEntry) == 32 && offsetof(AsnLsnMappingEntry, RecordLsn) == 16);
static_assert(sizeof(RvdLogLsnEntry) == 16 && offsetof(RvdLogLsnEntry, HeaderAndMetaDataSize) == 8);

static void CheckSequenceNumbers()
{
    RvdLogAsn asn;
    RvdLogLsn lsn;
    expect(std::bit_cast<std::uint64_t>(asn) == 0 && std::bit_cast<std::int64_t>(lsn) == -1) << fatal;
    expect(!lsn.SetIfLarger(-2) && lsn.SetIfLarger(0)) << fatal;
    expect(!lsn.SetIfLarger(0) && (lsn += 0) == RvdLogLsn::Min()) << fatal;
    RvdLogAsn high(std::uint64_t{1} << 63);
    expect(asn.SetIfLarger(high) && !asn.SetIfLarger(INT64_MAX)) << fatal;
    expect(std::bit_cast<std::uint64_t>(asn) == high.Get()) << fatal;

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
    expect(winners == iterations && asn.Get() == high.Get() + iterations) << fatal;
    expect(lsn.Get() == workers * iterations) << fatal;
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
    expect(user.UserMetaData == reinterpret_cast<std::byte*>(&user + 1)) << fatal;
    expect(checkpoint.AsnLsnMappingArray == reinterpret_cast<AsnLsnMappingEntry*>(&checkpoint + 1)) << fatal;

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
    expect(ktl::status::succeeded(RvdLogManager::Create(KTL_TAG_TEST, allocator, manager))) << fatal;
    expect(ktl::status::succeeded(manager->Activate(nullptr, active))) << fatal;
    guid.CreateNew();
    RvdLogStreamId streamId(guid);
    guid.CreateNew();
    RvdLogStreamType streamType(guid);
    expect(manager->RegisterVerificationCallback(streamType, VerifyRecord) == STATUS_SUCCESS) << fatal;
    expect(manager->RegisterVerificationCallback(streamType, VerifyRecord) == STATUS_OBJECT_NAME_EXISTS) << fatal;
    RvdLog::SPtr log;
    auto checkAndClose = [&] {
        std::wstring type;
        expect(ktl::status::succeeded(log->QueryLogType(type)) && type == L"123456789012345") << fatal;
        KAsyncEvent closed;
        KAsyncEvent::WaitContext::SPtr wait;
        expect(ktl::status::succeeded(closed.CreateWaitContext(KTL_TAG_TEST, allocator, wait))) << fatal;
        expect(ktl::status::succeeded(log->SetShutdownEvent(&closed))) << fatal;
        log.Reset();
        wait->StartWaitUntilSet(nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
    };

    {
        RvdLogManager::AsyncCreateLog::SPtr create;
        expect(ktl::status::succeeded(manager->CreateAsyncCreateLogContext(create))) << fatal;
        for (auto invalid : {std::wstring{}, path + std::wstring(512, L'a'), path + std::wstring(1, L'\0')})
        {
            create->StartCreateLog(invalid, id, L"type", 32 * 1024 * 1024, 4, 1024 * 1024, log, nullptr, done);
            expect(done.WaitForCompletion() == STATUS_OBJECT_PATH_INVALID && !log) << fatal;
            create->Reuse();
        }
        auto source = path + L".unused";
        std::wstring type = L"12345678901234567890";
        create->StartCreateLog(std::wstring_view(source).substr(0, path.size()), id, type,
            32 * 1024 * 1024, 4, 1024 * 1024, RvdLogManager::AsyncCreateLog::FlagSparseFile,
            log, nullptr, done);
        source.clear();
        type.clear();
        expect(done.WaitForCompletion() == STATUS_SUCCESS && fs::exists(file)) << fatal;
    }
    {
        RvdLog::AsyncCreateLogStreamContext::SPtr create;
        RvdLogStream::SPtr stream;
        expect(ktl::status::succeeded(log->CreateAsyncCreateLogStreamContext(create))) << fatal;
        create->StartCreateLogStream(streamId, streamType, stream, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
        RvdLogStream::AsyncWriteContext::SPtr write;
        expect(ktl::status::succeeded(stream->CreateAsyncWriteContext(write))) << fatal;
        KBuffer::SPtr metadata;
        KIoBuffer::SPtr data;
        void* bytes;
        expect(ktl::status::succeeded(KBuffer::Create(1, metadata, allocator))) << fatal;
        *static_cast<std::byte*>(metadata->GetBuffer()) = std::byte{42};
        expect(ktl::status::succeeded(KIoBuffer::CreateSimple(4096, data, bytes, allocator))) << fatal;
        std::memset(bytes, 0x5a, 4096);
        write->StartWrite(RvdLogAsn(7), 3, metadata, data, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
    }
    checkAndClose();
    {
        RvdLogManager::AsyncQueryLogId::SPtr query;
        expect(ktl::status::succeeded(manager->CreateAsyncQueryLogIdContext(query))) << fatal;
        RvdLogId found;
        query->StartQueryLogId(L"/rVdLoG/reserved.log", found, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_ACCESS_DENIED) << fatal;
        query->Reuse();
        query->StartQueryLogId(path, found, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS && found.Get() == id.Get()) << fatal;
        RvdLogManager::AsyncOpenLog::SPtr open;
        expect(ktl::status::succeeded(manager->CreateAsyncOpenLogContext(open))) << fatal;
        open->StartOpenLog(path, log, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
    }
    {
        RvdLog::AsyncOpenLogStreamContext::SPtr open;
        RvdLogStream::SPtr stream;
        expect(ktl::status::succeeded(log->CreateAsyncOpenLogStreamContext(open))) << fatal;
        open->StartOpenLogStream(streamId, stream, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
        RvdLogStream::AsyncReadContext::SPtr read;
        expect(ktl::status::succeeded(stream->CreateAsyncReadContext(read))) << fatal;
        KBuffer::SPtr metadata;
        KIoBuffer::SPtr data;
        std::uint64_t version = 0;
        read->StartRead(RvdLogAsn(7), &version, metadata, data, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS && version == 3) << fatal;
        expect(ktl::status::succeeded(VerifyRecord(static_cast<std::byte*>(metadata->GetBuffer()), metadata->QuerySize(), data))) << fatal;
        expect(*static_cast<std::byte const*>(data->First()->GetBuffer()) == std::byte{0x5a}) << fatal;

        stream->Truncate(7, 7);
        stream->Truncate(6, 6);
        RvdLogAsn low, high, truncated;
        expect(stream->QueryRecordRange(&low, &high, &truncated) == STATUS_SUCCESS) << fatal;
        expect(low.Get() == 7 && high == low && truncated == low) << fatal;
    }
    checkAndClose();
    {
        RvdLogManager::AsyncDeleteLog::SPtr remove;
        expect(ktl::status::succeeded(manager->CreateAsyncDeleteLogContext(remove))) << fatal;
        remove->StartDeleteLog(path, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS && !fs::exists(file)) << fatal;
    }
    expect(manager->UnRegisterVerificationCallback(streamType)) << fatal;
    expect(!manager->QueryVerificationCallback(streamType)) << fatal;
    manager->Deactivate();
    expect(ktl::status::succeeded(active.WaitForCompletion())) << fatal;
}

namespace
{
    const boost::ut::suite<"KLogPath"> tests = []
    {
        using boost::ut::operator""_test;
        "KLogPath/SequenceNumbers"_test = [] { CheckSequenceNumbers(); };
        "KLogPath/WriteReopenAndRead"_test = [] { CheckLogPath(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
