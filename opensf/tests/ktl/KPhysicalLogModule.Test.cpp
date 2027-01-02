import std;
import boost.ut;
import opensf.ktl.physical_log;

using boost::ut::expect;
using boost::ut::fatal;

static_assert(sizeof(RvdLogStream::RecordMetadata) == 32 && alignof(RvdLogStream::RecordMetadata) == 8);

static ktl::StatusCode VerifyRecord(std::byte const* metadata, std::uint32_t size, KIoBuffer::SPtr const& data)
{
    return size == 1 && metadata[0] == std::byte{42} && data && data->QuerySize() == 4096
        ? ktl::status::success : K_STATUS_LOG_STRUCTURE_FAULT;
}

void CheckPhysicalLog(KAllocator& allocator, std::filesystem::path const& file, std::wstring const& path)
{
    namespace fs = std::filesystem;
    expect(ktl::log::default_path(opensf::guid{}) == L"/RvdLog/Log{00000000-0000-0000-0000-000000000000}.log");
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
    expect(manager->RegisterVerificationCallback(streamType, VerifyRecord) == ktl::status::success) << fatal;
    expect(manager->RegisterVerificationCallback(streamType, VerifyRecord) == ktl::status::object_name_exists) << fatal;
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
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    };

    {
        RvdLogManager::AsyncCreateLog::SPtr create;
        expect(ktl::status::succeeded(manager->CreateAsyncCreateLogContext(create))) << fatal;
        for (auto invalid : {std::wstring{}, path + std::wstring(512, L'a'), path + std::wstring(1, L'\0')})
        {
            create->StartCreateLog(invalid, id, L"type", 32 * 1024 * 1024, 4, 1024 * 1024, log, nullptr, done);
            expect(done.WaitForCompletion() == ktl::status::object_path_invalid && !log) << fatal;
            create->Reuse();
        }
        auto source = path + L".unused";
        std::wstring type = L"12345678901234567890";
        create->StartCreateLog(std::wstring_view(source).substr(0, path.size()), id, type,
            32 * 1024 * 1024, 4, 1024 * 1024, RvdLogManager::AsyncCreateLog::FlagSparseFile,
            log, nullptr, done);
        source.clear();
        type.clear();
        expect(done.WaitForCompletion() == ktl::status::success && fs::exists(file)) << fatal;
    }
    {
        RvdLog::AsyncCreateLogStreamContext::SPtr create;
        RvdLogStream::SPtr stream;
        expect(ktl::status::succeeded(log->CreateAsyncCreateLogStreamContext(create))) << fatal;
        create->StartCreateLogStream(streamId, streamType, stream, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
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
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    }
    checkAndClose();
    {
        RvdLogManager::AsyncQueryLogId::SPtr query;
        expect(ktl::status::succeeded(manager->CreateAsyncQueryLogIdContext(query))) << fatal;
        RvdLogId found;
        query->StartQueryLogId(L"/rVdLoG/reserved.log", found, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::access_denied) << fatal;
        query->Reuse();
        query->StartQueryLogId(path, found, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success && found.Get() == id.Get()) << fatal;
        RvdLogManager::AsyncOpenLog::SPtr open;
        expect(ktl::status::succeeded(manager->CreateAsyncOpenLogContext(open))) << fatal;
        open->StartOpenLog(path, log, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    }
    {
        RvdLog::AsyncOpenLogStreamContext::SPtr open;
        RvdLogStream::SPtr stream;
        expect(ktl::status::succeeded(log->CreateAsyncOpenLogStreamContext(open))) << fatal;
        RvdLogStreamId checkpoint{KGuid{0xc9dc46e5, 0xb669, 0x4a25, 0xa9, 0xe2, 0x0d, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
        open->StartOpenLogStream(checkpoint, stream, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::not_found && !stream) << fatal;
        open->Reuse();
        guid.CreateNew();
        open->StartOpenLogStream(RvdLogStreamId(guid), stream, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::object_name_not_found && !stream) << fatal;
        open->Reuse();
        open->StartOpenLogStream(streamId, stream, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success && stream) << fatal;

        // Reuse the same context to exercise the already-open path, without another recovery.
        open->Reuse();
        RvdLogStream::SPtr second;
        open->StartOpenLogStream(streamId, second, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success && second.RawPtr() == stream.RawPtr()) << fatal;
        stream.Reset();
        stream = std::move(second);
        KArray<RvdLogStream::RecordMetadata> records(allocator);
        expect(stream->QueryRecords(7, 7, records) == ktl::status::success && records.Count() == 1) << fatal;
        expect(records[0].Asn.Get() == 7 && records[0].Version == 3 &&
               records[0].Disposition == RvdLogStream::eDispositionPersisted);
        RvdLogStream::AsyncReadContext::SPtr read;
        expect(ktl::status::succeeded(stream->CreateAsyncReadContext(read))) << fatal;
        KBuffer::SPtr metadata;
        KIoBuffer::SPtr data;
        std::uint64_t version = 0;
        read->StartRead(RvdLogAsn(7), &version, metadata, data, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success && version == 3) << fatal;
        expect(ktl::status::succeeded(VerifyRecord(static_cast<std::byte*>(metadata->GetBuffer()), metadata->QuerySize(), data))) << fatal;
        expect(*static_cast<std::byte const*>(data->First()->GetBuffer()) == std::byte{0x5a}) << fatal;

        stream->Truncate(7, 7);
        stream->Truncate(6, 6);
        RvdLogAsn low, high, truncated;
        expect(stream->QueryRecordRange(&low, &high, &truncated) == ktl::status::success) << fatal;
        expect(low.Get() == 7 && high == low && truncated == low) << fatal;
    }
    checkAndClose();
    {
        // Damage only the trailing master block. Recovery must use the intact first copy.
        std::fstream container(file, std::ios::binary | std::ios::in | std::ios::out);
        container.exceptions(std::ios::badbit | std::ios::failbit);
        container.seekg(-1, std::ios::end);
        auto last = container.get();
        container.seekp(-1, std::ios::end);
        container.put(static_cast<char>(last ^ 1));
        container.close();

        RvdLogManager::AsyncOpenLog::SPtr open;
        expect(ktl::status::succeeded(manager->CreateAsyncOpenLogContext(open))) << fatal;
        open->StartOpenLog(path, log, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    }
    checkAndClose();
    {
        RvdLogManager::AsyncDeleteLog::SPtr remove;
        expect(ktl::status::succeeded(manager->CreateAsyncDeleteLogContext(remove))) << fatal;
        remove->StartDeleteLog(path, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success && !fs::exists(file)) << fatal;
    }
    expect(manager->UnRegisterVerificationCallback(streamType)) << fatal;
    expect(!manager->QueryVerificationCallback(streamType)) << fatal;
    manager->Deactivate();
    expect(ktl::status::succeeded(active.WaitForCompletion())) << fatal;
}
