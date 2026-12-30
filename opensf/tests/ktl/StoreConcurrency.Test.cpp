#include "data/tstore/StoreTestTypes.h"
#include "data/utilities/StatusConverter.h"
#include "data/reliableconcurrentqueue/QueueInterfaces.h"
#include "data/reliableconcurrentqueue/ConcurrentQueue.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;

    template<class List>
    void CheckRecursiveUpdate(KAllocator & allocator)
    {
        typename List::SPtr list;
        expect(ktl::status::succeeded(List::Create(allocator, list))) << fatal;
        expect(list->TryAdd(1, 10)) << fatal;
        // TryUpdate holds the node lock while checking the caller's predicate.
        auto compare = [&](std::uint32_t current, std::uint32_t expected) {
            std::uint32_t observed = 0;
            return list->TryGetValue(1, observed) && observed == current && current == expected;
        };
        expect(list->TryUpdate(1, 20, 10, compare));
        std::uint32_t value = 0;
        expect(list->TryGetValue(1, value) && value == 20);
        expect(list->TryAdd(3, 30) && list->TryAdd(2, 25));
        expect(list->TryRemove(2, value) && value == 25);
        expect(!list->ContainsKey(2) && list->FindNode(2)->Key == 3);
        expect(list->TryAdd(2, 26) && list->TryGetValue(2, value) && value == 26);
    }

    const suite<"StoreConcurrency"> tests = []
    {
        "StoreConcurrency/MetadataCannotBeReacquiredAfterLastRelease"_test = []
        {
            using namespace Data::TStore;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            KGuid id;
            id.CreateNew();
            StoreTraceComponent::SPtr trace;
            expect(ktl::status::succeeded(StoreTraceComponent::Create(id, 1, 1, allocator, trace))) << fatal;
            KString::SPtr name;
            expect(ktl::status::succeeded(KString::Create(name, allocator, L"checkpoint"))) << fatal;
            FileMetadata::SPtr file;
            expect(ktl::status::succeeded(FileMetadata::Create(1, *name, 1, 1, 0, 0, false, allocator, *trace, file))) << fatal;
            expect(file->TryAddReference() && file->ReferenceCount == 2) << fatal;
            ktl::SyncAwait(file->ReleaseReferenceAsync());
            ktl::SyncAwait(file->ReleaseReferenceAsync());
            expect(!file->TryAddReference() && file->ReferenceCount == 0);

            MetadataTable::SPtr table;
            expect(ktl::status::succeeded(MetadataTable::Create(allocator, table))) << fatal;
            expect(table->TryAddReference()) << fatal;
            ktl::SyncAwait(table->ReleaseReferenceAsync());
            ktl::SyncAwait(table->ReleaseReferenceAsync());
            expect(!table->TryAddReference());
        };

        "StoreConcurrency/OffsetAndCacheFlagsPreserveTheHeldLock"_test = []
        {
            using namespace Data::TStore;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            KGuid id;
            id.CreateNew();
            StoreTraceComponent::SPtr trace;
            expect(ktl::status::succeeded(StoreTraceComponent::Create(id, 1, 1, allocator, trace))) << fatal;
            InsertedVersionedItem<int>::SPtr item;
            expect(ktl::status::succeeded(InsertedVersionedItem<int>::Create(allocator, item))) << fatal;
            item->AcquireLock();
            item->SetInUse(true);
            item->SetIsInMemory(true);
            constexpr std::int64_t offset = (1LL << 61) - 1;
            item->SetOffset(offset, *trace);
            expect(item->GetLockBit() && item->GetInUse() && item->IsInMemory());
            item->SetIsInMemory(false);
            expect(item->GetLockBit() && item->GetInUse() && item->GetOffset() == offset);
            item->ReleaseLock(*trace);
            expect(!item->GetLockBit() && !item->IsInMemory() && item->GetInUse() && item->GetOffset() == offset);
        };

        "StoreConcurrency/ConcurrentQueuePublishesValuesAcrossSlotReuse"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            using Segment = Data::Collections::ConcurrentQueueSegment<std::int64_t>;
            Segment::SPtr queue;
            expect(ktl::status::succeeded(Segment::Create(system->NonPagedAllocator(), 8, queue))) << fatal;
            constexpr std::int64_t count = 2048;
            auto produce = [&](std::int64_t first) {
                for (auto i = first; i <= count; i += 2)
                {
                    while (!queue->TryEnqueue(i)) { std::this_thread::yield(); }
                }
            };
            std::jthread odd(produce, 1);
            std::jthread even(produce, 2);
            std::array<bool, count + 1> seen{};
            for (std::int64_t i = 0; i < count; ++i)
            {
                std::int64_t value = 0;
                while (!queue->TryDequeue(value)) { std::this_thread::yield(); }
                expect(value > 0 && value <= count && !seen[value]) << fatal;
                seen[value] = true;
            }
            expect(queue->IsEmpty());
        };

        "StoreConcurrency/PrimeLockPreservesSfFailureCodes"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            LockManager::SPtr manager;
            expect(ktl::status::succeeded(LockManager::Create(system->NonPagedAllocator(), manager))) << fatal;
            ktl::SyncAwait(manager->OpenAsync());
            auto expectFailure = [&](ktl::StatusCode expected) {
                try
                {
                    ktl::SyncAwait(manager->AcquirePrimeLockAsync(LockMode::Exclusive, Common::TimeSpan::Zero));
                    expect(false) << "Unexpected prime lock grant";
                }
                catch (ktl::Exception const& error)
                {
                    expect(error.GetStatus() == expected);
                }
            };
            ktl::SyncAwait(manager->AcquirePrimeLockAsync(LockMode::Shared, Common::TimeSpan::Zero));
            expectFailure(StatusConverter::Timeout);
            manager->ReleasePrimeLock(LockMode::Shared);
            ktl::SyncAwait(manager->CloseAsync());
            expectFailure(StatusConverter::ObjectClosed);
        };

        "StoreConcurrency/UpdateLocksAreDirectionalAndRecomputeOnRelease"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            LockManager::SPtr manager;
            expect(ktl::status::succeeded(LockManager::Create(system->NonPagedAllocator(), manager))) << fatal;
            ktl::SyncAwait(manager->OpenAsync());
            auto acquire = [&](std::int64_t owner, LockMode::Enum mode) {
                return ktl::SyncAwait(manager->AcquireLockAsync(owner, 7, mode, Common::TimeSpan::Zero));
            };
            auto shared = acquire(1, LockMode::Shared);
            auto update = acquire(2, LockMode::Update);
            expect(shared->GetStatus() == LockStatus::Granted && update->GetStatus() == LockStatus::Granted) << fatal;
            expect(acquire(3, LockMode::Shared)->GetStatus() == LockStatus::Timeout);
            expect(manager->ReleaseLock(*update) == UnlockStatus::Success);
            auto second = acquire(3, LockMode::Shared);
            expect(second->GetStatus() == LockStatus::Granted) << fatal;
            expect(acquire(4, LockMode::Exclusive)->GetStatus() == LockStatus::Timeout);
            expect(manager->ReleaseLock(*second) == UnlockStatus::Success);
            expect(manager->ReleaseLock(*shared) == UnlockStatus::Success);
            auto exclusive = acquire(4, LockMode::Exclusive);
            expect(exclusive->GetStatus() == LockStatus::Granted) << fatal;
            auto timeout = Common::TimeSpan::FromSeconds(5);
            auto firstReader = manager->AcquireLockAsync(5, 7, LockMode::Shared, timeout);
            auto secondReader = manager->AcquireLockAsync(6, 7, LockMode::Shared, timeout);
            auto writer = manager->AcquireLockAsync(7, 7, LockMode::Exclusive, timeout);
            expect(manager->ReleaseLock(*exclusive) == UnlockStatus::Success);
            auto a = ktl::SyncAwait(firstReader);
            auto b = ktl::SyncAwait(secondReader);
            expect(a->GetStatus() == LockStatus::Granted && b->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*a) == UnlockStatus::Success);
            expect(!writer.IsComplete());
            expect(manager->ReleaseLock(*b) == UnlockStatus::Success);
            auto last = ktl::SyncAwait(writer);
            expect(last->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*last) == UnlockStatus::Success);
            ktl::SyncAwait(manager->CloseAsync());
        };

        "StoreConcurrency/ReaderBatchNeedsNoListGrowthAfterResourceCreation"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            LockManager::SPtr manager;
            LockHashValue::SPtr entry;
            expect(ktl::status::succeeded(LockManager::Create(allocator, manager))) << fatal;
            expect(ktl::status::succeeded(LockHashValue::Create(allocator, entry))) << fatal;
            auto& resource = entry->ResourceControlBlock;
            auto const waitingCapacity = resource.WaitingQueue.capacity();
            auto const grantedCapacity = resource.GrantedList.capacity();
            for (std::int64_t owner = 1; owner <= 16; ++owner)
            {
                LockControlBlock::SPtr reader;
                expect(ktl::status::succeeded(LockControlBlock::Create(*manager, owner, 7, LockMode::Shared,
                    Common::TimeSpan::MaxValue, LockStatus::Pending, false, allocator, reader))) << fatal;
                expect(ktl::status::succeeded(resource.Enqueue(reader))) << fatal;
            }
            for (auto const& reader : resource.WaitingQueue)
            {
                expect(ktl::status::succeeded(resource.AddGranted(reader))) << fatal;
            }
            expect(resource.WaitingQueue.capacity() == waitingCapacity);
            expect(resource.GrantedList.capacity() == grantedCapacity);
        };

        "StoreConcurrency/UpgradesPrecedeOrdinaryWaitersInArrivalOrder"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            LockManager::SPtr manager;
            expect(ktl::status::succeeded(LockManager::Create(system->NonPagedAllocator(), manager))) << fatal;
            ktl::SyncAwait(manager->OpenAsync());
            auto acquire = [&](std::int64_t owner, LockMode::Enum mode) {
                return manager->AcquireLockAsync(owner, 7, mode, Common::TimeSpan::FromSeconds(5));
            };
            auto first = ktl::SyncAwait(acquire(1, LockMode::Shared));
            auto second = ktl::SyncAwait(acquire(2, LockMode::Shared));
            auto writer = acquire(3, LockMode::Exclusive);
            auto upgrade1 = acquire(1, LockMode::Exclusive);
            auto upgrade2 = acquire(2, LockMode::Exclusive);

            expect(manager->ReleaseLock(*second) == UnlockStatus::Success);
            auto a = ktl::SyncAwait(upgrade1);
            expect(a->GetStatus() == LockStatus::Granted && !upgrade2.IsComplete() && !writer.IsComplete());
            expect(manager->ReleaseLock(*a) == UnlockStatus::Success);
            expect(manager->ReleaseLock(*first) == UnlockStatus::Success);
            auto b = ktl::SyncAwait(upgrade2);
            expect(b->GetStatus() == LockStatus::Granted && !writer.IsComplete());
            expect(manager->ReleaseLock(*b) == UnlockStatus::Success);
            auto last = ktl::SyncAwait(writer);
            expect(last->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*last) == UnlockStatus::Success);
            ktl::SyncAwait(manager->CloseAsync());
        };

        "StoreConcurrency/ExpiringHeadAdmitsCompatibleReader"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            LockManager::SPtr manager;
            expect(ktl::status::succeeded(LockManager::Create(system->NonPagedAllocator(), manager))) << fatal;
            ktl::SyncAwait(manager->OpenAsync());
            auto held = ktl::SyncAwait(manager->AcquireLockAsync(1, 7, LockMode::Shared, Common::TimeSpan::Zero));
            auto writer = manager->AcquireLockAsync(2, 7, LockMode::Exclusive, Common::TimeSpan::FromMilliseconds(100));
            auto reader = manager->AcquireLockAsync(3, 7, LockMode::Shared, Common::TimeSpan::FromSeconds(5));
            expect(!reader.IsComplete());
            auto expired = ktl::SyncAwait(writer);
            expect(expired->GetStatus() == LockStatus::Timeout && expired->GetCount() == 0);
            expired->Close();
            auto admitted = ktl::SyncAwait(reader);
            expect(admitted->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*admitted) == UnlockStatus::Success);
            expect(manager->ReleaseLock(*held) == UnlockStatus::Success);
            ktl::SyncAwait(manager->CloseAsync());
        };

        "StoreConcurrency/TransactionCloseReleasesRepeatedPrimeAndKeyLocks"_test = []
        {
            using namespace Data::Utilities;
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            LockManager::SPtr manager;
            expect(ktl::status::succeeded(LockManager::Create(allocator, manager))) << fatal;
            ktl::SyncAwait(manager->OpenAsync());
            KGuid id;
            id.CreateNew();
            Data::TStore::StoreTraceComponent::SPtr trace;
            expect(ktl::status::succeeded(Data::TStore::StoreTraceComponent::Create(id, 1, 1, allocator, trace))) << fatal;
            KStringComparer::SPtr comparer;
            expect(ktl::status::succeeded(KStringComparer::Create(allocator, comparer))) << fatal;
            using Transaction = Data::TStore::StoreTransaction<KString::SPtr, int>;
            Transaction::SPtr transaction;
            expect(ktl::status::succeeded(Transaction::Create(1, 1, *comparer, *trace, allocator, transaction))) << fatal;
            auto timeout = Common::TimeSpan::FromSeconds(5);
            for (bool reacquire : {false, true})
            {
                ktl::SyncAwait(transaction->AcquirePrimeLockAsync(*manager, LockMode::Shared, timeout, reacquire));
                ktl::SyncAwait(transaction->AcquireKeyLockAsync(*manager, 7, LockMode::Exclusive, timeout));
            }
            auto prime = manager->AcquirePrimeLockAsync(LockMode::Exclusive, timeout);
            auto key = manager->AcquireLockAsync(2, 7, LockMode::Exclusive, timeout);
            expect(!prime.IsComplete() && !key.IsComplete());
            auto blocker = ktl::SyncAwait(manager->AcquireLockAsync(2, 8, LockMode::Exclusive, timeout));
            auto pending = transaction->AcquireKeyLockAsync(*manager, 8, LockMode::Shared, timeout);
            expect(!pending.IsComplete());
            transaction->Close();
            transaction->Close();
            ktl::SyncAwait(prime);
            manager->ReleasePrimeLock(LockMode::Exclusive);
            auto granted = ktl::SyncAwait(key);
            expect(granted->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*granted) == UnlockStatus::Success);

            // A grant arriving after close must be returned to the manager.
            expect(manager->ReleaseLock(*blocker) == UnlockStatus::Success);
            ktl::StatusCode status = STATUS_SUCCESS;
            try { ktl::SyncAwait(pending); }
            catch (ktl::Exception const& e) { status = e.GetStatus(); }
            expect(status == StatusConverter::TransactionAborted);
            auto afterClose = ktl::SyncAwait(manager->AcquireLockAsync(2, 8, LockMode::Exclusive, Common::TimeSpan::Zero));
            expect(afterClose->GetStatus() == LockStatus::Granted);
            expect(manager->ReleaseLock(*afterClose) == UnlockStatus::Success);
            ktl::SyncAwait(manager->CloseAsync());
        };

        "StoreConcurrency/WriteSetUsesValueEqualityAndSnapshotsSortedKeys"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            Data::Utilities::KStringComparer::SPtr comparer;
            expect(ktl::status::succeeded(Data::Utilities::KStringComparer::Create(allocator, comparer))) << fatal;
            using WriteSet = Data::TStore::WriteSetStoreComponent<KString::SPtr, int>;
            WriteSet::SPtr writes;
            auto hash = +[](KString::SPtr const&) -> std::uint32_t { return 1; };
            expect(ktl::status::succeeded(WriteSet::Create(hash, *comparer, allocator, writes))) << fatal;
            auto key = [&](wchar_t const * text) {
                KString::SPtr result;
                expect(ktl::status::succeeded(KString::Create(result, allocator, text))) << fatal;
                return result;
            };
            auto add = [&](wchar_t const * text, std::int64_t version, int value, bool idempotent = true) {
                using Item = Data::TStore::InsertedVersionedItem<int>;
                Item::SPtr item;
                expect(ktl::status::succeeded(Item::Create(allocator, item))) << fatal;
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
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            KGuid id;
            id.CreateNew();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(id, 1, allocator);
            TStoreTests::MockTransactionalReplicator::SPtr replicator;
            expect(ktl::status::succeeded(TStoreTests::MockTransactionalReplicator::Create(allocator, false, replicator))) << fatal;
            replicator->Initialize(*trace);
            for (std::int64_t version : {10, 10, 20, 40})
            {
                replicator->CommitSequenceNumber = version;
                std::int64_t observed = 0;
                expect(ktl::status::succeeded(ktl::SyncAwait(replicator->RegisterAsync(observed)))) << fatal;
                expect(observed == version);
            }
            TxnReplicator::TryRemoveVersionResult::SPtr first, repeated;
            expect(ktl::status::succeeded(replicator->TryRemoveVersion(1, 10, 30, first))) << fatal;
            expect(ktl::status::succeeded(replicator->TryRemoveVersion(1, 10, 30, repeated))) << fatal;
            expect(first->EnumerationSet.size() == 2 && first->EnumerationSet.contains(10) && first->EnumerationSet.contains(20));
            expect(first->EnumerationCompletionNotifications.size() == 2) << fatal;
            expect(repeated->EnumerationSet == first->EnumerationSet && repeated->EnumerationCompletionNotifications.empty());
            // A second provider with the same low 32 bits still needs its own notifications.
            TxnReplicator::TryRemoveVersionResult::SPtr other;
            expect(ktl::status::succeeded(replicator->TryRemoveVersion((1LL << 40) + 1, 10, 30, other))) << fatal;
            expect(other->EnumerationCompletionNotifications.size() == 2);
            auto pending = replicator->TryRemoveCheckpointAsync(10, 30);
            expect(!pending.IsComplete());
            expect(ktl::status::succeeded(replicator->UnRegister(20)));
            expect(ktl::status::succeeded(replicator->UnRegister(10)));
            expect(!pending.IsComplete());
            for (auto const& notification : first->EnumerationCompletionNotifications)
            {
                expect(first->EnumerationSet.contains(notification->VisibilitySequenceNumber));
                expect(notification->IsNotificationCompleted == (notification->VisibilitySequenceNumber == 20));
            }
            expect(ktl::status::succeeded(replicator->UnRegister(10)));
            expect(ktl::status::succeeded(ktl::SyncAwait(pending)));
            expect(ktl::status::succeeded(ktl::SyncAwait(replicator->TryRemoveCheckpointAsync(10, 40))));
            expect(ktl::status::succeeded(replicator->UnRegister(40)));
        };

        "StoreConcurrency/SkipListUpdateCanReadTheSameNode"_test = []
        {
            KtlSystem * system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            CheckRecursiveUpdate<Data::Utilities::ConcurrentSkipList<std::uint32_t, std::uint32_t>>(system->NonPagedAllocator());
            CheckRecursiveUpdate<Data::TStore::FastSkipList<std::uint32_t, std::uint32_t>>(system->NonPagedAllocator());
        };

        "StoreConcurrency/ConcurrentKeyBatchesReplaceInitialEstimate"_test = []
        {
            KtlSystem * system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            Data::TStore::KeySizeEstimator::SPtr estimator;
            expect(ktl::status::succeeded(Data::TStore::KeySizeEstimator::Create(system->NonPagedAllocator(), estimator))) << fatal;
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
