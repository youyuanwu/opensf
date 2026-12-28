#include "data/tstore/StoreTestTypes.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;

    template<class List>
    void CheckRecursiveUpdate(KAllocator & allocator)
    {
        typename List::SPtr list;
        expect(NT_SUCCESS(List::Create(allocator, list))) << fatal;
        expect(list->TryAdd(1, 10)) << fatal;
        // TryUpdate holds the node lock while checking the caller's predicate.
        auto compare = [&](ULONG current, ULONG expected) {
            ULONG observed = 0;
            return list->TryGetValue(1, observed) && observed == current && current == expected;
        };
        expect(list->TryUpdate(1, 20, 10, compare));
        ULONG value = 0;
        expect(list->TryGetValue(1, value) && value == 20);
    }

    const suite<"StoreConcurrency"> tests = []
    {
        "StoreConcurrency/WriteSetUsesValueEqualityAndSnapshotsSortedKeys"_test = []
        {
            KtlSystem* system = nullptr;
            expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            Data::Utilities::KStringComparer::SPtr comparer;
            expect(NT_SUCCESS(Data::Utilities::KStringComparer::Create(allocator, comparer))) << fatal;
            using WriteSet = Data::TStore::WriteSetStoreComponent<KString::SPtr, int>;
            WriteSet::SPtr writes;
            auto hash = +[](KString::SPtr const&) -> ULONG { return 1; };
            expect(NT_SUCCESS(WriteSet::Create(hash, *comparer, allocator, writes))) << fatal;
            auto key = [&](LPCWSTR text) {
                KString::SPtr result;
                expect(NT_SUCCESS(KString::Create(result, allocator, text))) << fatal;
                return result;
            };
            auto add = [&](LPCWSTR text, LONG64 version, int value, bool idempotent = true) {
                using Item = Data::TStore::InsertedVersionedItem<int>;
                Item::SPtr item;
                expect(NT_SUCCESS(Item::Create(allocator, item))) << fatal;
                item->InitializeOnApply(version, value);
                writes->Add(idempotent, key(text), *item);
            };
            add(L"d", 3, 4);
            add(L"b", 3, 2);
            add(L"a", 3, 1);
            add(L"b", 2, 99);
            add(L"b", 3, 99);
            expect(writes->Read(key(L"b"))->GetValue() == 2);
            add(L"b", 4, 42);
            expect(writes->Read(key(L"b"))->GetValue() == 42);
            add(L"b", 1, 8, false);
            expect(writes->Read(key(L"b"))->GetValue() == 8);
            auto keys = writes->GetSortedKeyEnumerable(true, key(L"b"), true, key(L"d"));
            add(L"c", 4, 3);
            writes.Reset();
            expect(keys->MoveNext() && keys->Current()->AsView() == L"b");
            expect(keys->MoveNext() && keys->Current()->AsView() == L"d");
            expect(!keys->MoveNext());
        };

        "StoreConcurrency/CheckpointWaitsForLastReaderOfEachVersion"_test = []
        {
            KtlSystem * system = nullptr;
            expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            KGuid id;
            id.CreateNew();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(id, 1, allocator);
            TStoreTests::MockTransactionalReplicator::SPtr replicator;
            expect(NT_SUCCESS(TStoreTests::MockTransactionalReplicator::Create(allocator, false, replicator))) << fatal;
            replicator->Initialize(*trace);
            for (LONG64 version : {10, 10, 20, 40})
            {
                replicator->CommitSequenceNumber = version;
                LONG64 observed = 0;
                expect(NT_SUCCESS(ktl::SyncAwait(replicator->RegisterAsync(observed)))) << fatal;
                expect(observed == version);
            }
            auto pending = replicator->TryRemoveCheckpointAsync(10, 30);
            expect(!pending.IsComplete());
            expect(NT_SUCCESS(replicator->UnRegister(20)));
            expect(NT_SUCCESS(replicator->UnRegister(10)));
            expect(!pending.IsComplete());
            expect(NT_SUCCESS(replicator->UnRegister(10)));
            expect(NT_SUCCESS(ktl::SyncAwait(pending)));
            expect(NT_SUCCESS(ktl::SyncAwait(replicator->TryRemoveCheckpointAsync(10, 40))));
            expect(NT_SUCCESS(replicator->UnRegister(40)));
        };

        "StoreConcurrency/SkipListUpdateCanReadTheSameNode"_test = []
        {
            KtlSystem * system = nullptr;
            expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            CheckRecursiveUpdate<Data::Utilities::ConcurrentSkipList<ULONG, ULONG>>(system->NonPagedAllocator());
            CheckRecursiveUpdate<Data::TStore::FastSkipList<ULONG, ULONG>>(system->NonPagedAllocator());
        };

        "StoreConcurrency/ConcurrentKeyBatchesReplaceInitialEstimate"_test = []
        {
            KtlSystem * system = nullptr;
            expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            Data::TStore::KeySizeEstimator::SPtr estimator;
            expect(NT_SUCCESS(Data::TStore::KeySizeEstimator::Create(system->NonPagedAllocator(), estimator))) << fatal;
            estimator->SetInitialEstimate(8);
            expect(estimator->GetEstimatedKeySize() == 8);
            {
                std::jthread first([&] {
                    for (int i = 0; i < 1024; ++i) estimator->AddKeySize(4LL << 20, 2);
                });
                for (int i = 0; i < 1024; ++i) estimator->AddKeySize(8LL << 20);
            }
            expect(estimator->GetEstimatedKeySize() == (4LL << 20));
        };
    };
}
