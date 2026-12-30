#include "data/utilities/OperationTypes.h"
#include "data/txnreplicator/logrecordlib/CopyTypes.h"
#include "data/txnreplicator/common/OperationDataStreamContext.h"
#include <winerror.h>
#include "data/txnreplicator/loggingreplicator/LogTypes.h"
#include "data/txnreplicator/loggingreplicator/MemoryLog.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Data::LogRecordLib;
    using namespace Data::LoggingReplicator;
    using namespace Data::Utilities;

    const suite<"LogRecords"> tests = []
    {
        "LogRecords/MemoryLogReadsAcrossChunksAndRespectsTruncation"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            auto id = PartitionedReplicaId::Create(KGuid{}, 1, allocator);
            MemoryLog::SPtr log;
            expect(MemoryLog::Create(*id, allocator, log) == STATUS_SUCCESS) << fatal;
            KFinally([&] { log->Dispose(); });
            auto const chunk = MemoryLog::ChunkSize;
            KBuffer::SPtr source, output;
            expect(KBuffer::Create(chunk + 4, source, allocator) == STATUS_SUCCESS) << fatal;
            expect(KBuffer::Create(8, output, allocator) == STATUS_SUCCESS) << fatal;
            auto bytes = static_cast<std::uint8_t*>(source->GetBuffer());
            std::memset(bytes, 0, chunk);
            std::memcpy(bytes + chunk - 1, "abcde", 5);
            expect(ktl::SyncAwait(log->AppendAsync(*source, 1, chunk + 3)) == STATUS_SUCCESS) << fatal;
            Data::Log::ILogicalLogReadStream::SPtr reader;
            expect(log->CreateReadStream(reader, 0) == STATUS_SUCCESS) << fatal;
            reader->SetPosition(chunk - 2);
            std::uint32_t read = 0;
            expect(ktl::SyncAwait(reader->ReadAsync(*output, read, 1, 7)) == STATUS_SUCCESS) << fatal;
            expect(read == 5 && reader->GetPosition() == chunk + 3);
            expect(std::memcmp(static_cast<std::uint8_t*>(output->GetBuffer()) + 1, "abcde", 5) == 0);
            expect(ktl::SyncAwait(log->TruncateHead(chunk)) == STATUS_SUCCESS) << fatal;
            expect(ktl::SyncAwait(log->TruncateTail(chunk + 2)) == STATUS_SUCCESS) << fatal;
            reader->SetPosition(chunk - 1);
            expect(ktl::SyncAwait(reader->ReadAsync(*output, read, 0, 8)) == STATUS_SUCCESS && read == 0);
            reader->SetPosition(chunk);
            expect(ktl::SyncAwait(reader->ReadAsync(*output, read, 0, 8)) == STATUS_SUCCESS) << fatal;
            expect(read == 2 && std::memcmp(output->GetBuffer(), "cd", 2) == 0);
            expect(ktl::SyncAwait(reader->CloseAsync()) == STATUS_SUCCESS);
        };

        "LogRecords/ReplayTracksPendingAndUnstableTransactionsAcrossBarrier"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            auto id = PartitionedReplicaId::Create(KGuid{}, 1, allocator);
            auto invalid = InvalidLogRecords::Create(allocator);
            constexpr std::int64_t lsn = (1LL << 40) + 11;
            auto head = IndexingLogRecord::Create(TxnReplicator::Epoch(2, 3), lsn, nullptr,
                *invalid->Inv_PhysicalLogRecord, allocator);
            auto map = LogRecordsMap::Create(*id, *head, *invalid, allocator);
            auto tx = TxnReplicator::TransactionBase::CreateTransaction(42, false, allocator);
            auto begin = BeginTransactionOperationLogRecord::Create(*tx, false, nullptr, nullptr, nullptr, nullptr,
                *invalid->Inv_PhysicalLogRecord, *invalid->Inv_TransactionLogRecord, allocator);
            begin->Lsn = lsn + 1;
            map->ProcessLogRecord(*begin);
            bool failed = false;
            auto pending = map->TransactionMapValue;
            expect(!pending->GetEarliestPendingTransaction(lsn + 1, failed) && !failed);
            expect(pending->GetEarliestPendingTransaction(lsn + 2, failed).RawPtr() == begin.RawPtr() && !failed);
            auto end = EndTransactionLogRecord::Create(*tx, true, false, *invalid->Inv_PhysicalLogRecord,
                *invalid->Inv_TransactionLogRecord, allocator);
            end->Lsn = lsn + 2;
            map->ProcessLogRecord(*end);
            expect(map->LastLogicalSequenceNumber == lsn + 2);
            expect(end->ParentTransactionRecord.RawPtr() == begin.RawPtr());
            expect(!pending->GetEarliestPendingTransaction(lsn + 1, failed) && failed);
            expect(!pending->GetEarliestPendingTransaction(lsn + 2, failed) && !failed);
        };

        "LogRecords/CopyContextAsyncBridgePreservesRecordAndEndOfStream"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            constexpr std::int64_t replica = (1LL << 40) + 7;
            auto id = PartitionedReplicaId::Create(KGuid{}, replica, allocator);
            auto invalid = InvalidLogRecords::Create(allocator);
            auto vector = ProgressVector::CreateZeroProgressVector(allocator);
            auto head = IndexingLogRecord::Create(TxnReplicator::Epoch(2, 3), 11, nullptr,
                *invalid->Inv_PhysicalLogRecord, allocator);
            auto copy = CopyContext::Create(*id, replica, *vector, *head, 27, -1, allocator);

            OperationData::CSPtr data;
            auto next = [&] {
                TxnReplicator::IOperationDataStream::AsyncGetNextContext::SPtr context;
                expect(copy->CreateAsyncGetNextContext(context) == S_OK) << fatal;
                KSynchronizer done;
                expect(context->StartGetNext(nullptr, done) == S_OK) << fatal;
                expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
                expect(context->GetResult(data) == S_OK) << fatal;
            };
            next();
            expect(data && data->BufferCount == 1) << fatal;
            BinaryReader reader(*(*data)[0], allocator);
            std::int64_t value;
            reader.Read(value);
            expect(value == replica);
            auto restored = ProgressVector::Create(allocator);
            restored->Read(reader, false);
            expect(restored->Equals(*vector));
            for (auto expected : {2, 3, 11, 27, -1})
            {
                reader.Read(value);
                expect(value == expected);
            }
            expect(reader.Position == reader.Length);
            next();
            expect(!data);
        };
    };
}
