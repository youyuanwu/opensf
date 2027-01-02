import std;
import boost.ut;
import opensf.ktl.logical_log;

using boost::ut::expect;
using boost::ut::fatal;

static_assert(sizeof(KtlLogManager::SharedLogContainerSettings) == 1080);
static_assert(sizeof(KLogicalLogInformation::StreamBlockHeader) == 72);
static_assert(sizeof(KLogicalLogInformation::MetadataBlockHeader) == 8);
static_assert(sizeof(KtlLogVerify::KtlMetadataHeader) == 24);

void CheckRecordQueries(KtlLogStream& stream, KAllocator& allocator)
{
    KSynchronizer done;
    KtlLogStream::AsyncQueryRecordContext::SPtr query;
    expect(stream.CreateAsyncQueryRecordContext(query) == ktl::status::success) << fatal;
    RvdLogStream::RecordDisposition disposition{};
    std::uint64_t version{};
    query->StartQueryRecord(7, &version, &disposition, nullptr, nullptr, nullptr, done);
    expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    expect(version == 3 && disposition == RvdLogStream::eDispositionPersisted);

    KtlLogStream::AsyncQueryRecordsContext::SPtr range;
    expect(stream.CreateAsyncQueryRecordsContext(range) == ktl::status::success) << fatal;
    KArray<RvdLogStream::RecordMetadata> records(allocator);
    range->StartQueryRecords(7, 7, records, nullptr, done);
    expect(done.WaitForCompletion() == ktl::status::success && records.Count() == 1) << fatal;
    expect(records[0].Asn.Get() == 7 && records[0].Version == version && records[0].Disposition == disposition);
}

void CheckLogicalRecord(KAllocator& allocator)
{
    using Info = KLogicalLogInformation;
    KBuffer::SPtr metadata;
    expect(KBuffer::Create(Info::FixedMetadataSize, metadata, allocator) == ktl::status::success) << fatal;
    KIoBuffer::SPtr data, tail;
    void* firstBytes;
    void* lastBytes;
    expect(KIoBuffer::CreateSimple(4096, data, firstBytes, allocator) == ktl::status::success) << fatal;
    expect(KIoBuffer::CreateSimple(4096, tail, lastBytes, allocator) == ktl::status::success) << fatal;
    std::memset(firstBytes, 0, 4096);
    std::memset(lastBytes, 0, 4096);
    data->AddIoBuffer(*tail);

    KGuid id;
    id.CreateNew();
    LLRecordObject record;
    expect(record.Initialize(0, 0, *metadata, data.RawPtr()) == ktl::status::success) << fatal;
    record.InitializeHeadersForNewRecord(KtlLogStreamId(id), 123, 5);
    // Cross both the metadata boundary and the first I/O element.
    std::array<std::byte, 8192> payload;
    payload.fill(std::byte{0x5a});
    auto* source = payload.data();
    std::uint32_t offset = 0;
    std::uint32_t remaining = payload.size();
    record.CopyFrom(source, offset, remaining);
    expect(remaining == 0 && record.GetDataSize() == payload.size()) << fatal;
    record.UpdateHeaderInformation(5, 0, Info::MetadataBlockHeader::IsEndOfLogicalRecord);

    LLRecordObject read;
    expect(read.Initialize(0, 0, *metadata, data.RawPtr()) == ktl::status::success) << fatal;
    expect(read.ValidateRecord() == ktl::status::success) << fatal;
    expect(read.GetStreamOffset() == 123 && read.GetVersion() == 5 && read.GetDataSize() == payload.size());
    expect(read.GetStreamBlockHeader()->StreamId.Get() == id && static_cast<std::byte*>(lastBytes)[0] == payload[0]);
    static_cast<std::byte*>(lastBytes)[0] ^= std::byte{1};
    expect(read.ValidateRecord() == K_STATUS_LOG_STRUCTURE_FAULT);

    // An offset into a missing first I/O element cannot supply a stream header.
    read.GetMetadataBlockHeader()->OffsetToStreamHeader = Info::FixedMetadataSize;
    data->Clear();
    expect(read.InitializeExisting(false) == ktl::status::invalid_parameter);
}
