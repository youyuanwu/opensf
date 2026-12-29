#include "data/utilities/OperationTypes.h"
#include "data/txnreplicator/logrecordlib/CopyTypes.h"
#include "data/txnreplicator/common/OperationDataStreamContext.h"

import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Data::LogRecordLib;
    using namespace Data::Utilities;

    const suite<"LogRecords"> tests = []
    {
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
