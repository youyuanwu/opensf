#include "data/txnreplicator/testcommon/ProviderTestTypes.h"
#include "data/txnreplicator/statemanager/ManagerTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

namespace
{
    using namespace Data::StateManager;
    using boost::ut::expect;
    using boost::ut::fatal;

    struct SnapshotFixture
    {
        KtlSystem* system = nullptr;
        KGuid partition;
        MetadataManager::SPtr manager;

        SnapshotFixture()
        {
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            auto& allocator = system->NonPagedAllocator();
            partition.CreateNew();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(partition, 1, allocator);
            expect(ktl::status::succeeded(MetadataManager::Create(*trace, allocator, manager))) << fatal;
        }

        ~SnapshotFixture()
        {
            manager.Reset();
            system->Shutdown();
        }

        Metadata::SPtr Create(wchar_t const * uri, std::int64_t id, MetadataMode::Enum mode, bool transient = false)
        {
            auto& allocator = system->NonPagedAllocator();
            KUri::CSPtr name;
            KString::SPtr type;
            expect(ktl::status::succeeded(KUri::Create(KUriView(uri), allocator, name))) << fatal;
            expect(ktl::status::succeeded(KString::Create(type, allocator, L"TestStateProvider"))) << fatal;
            FactoryArguments args(*name, id, *type, partition, 1);
            auto provider = TxnReplicator::TestCommon::TestStateProvider::Create(args, allocator);
            Metadata::SPtr metadata;
            expect(ktl::status::succeeded(Metadata::Create(*name, *type, *provider, nullptr, id, 0,
                mode, transient, allocator, metadata))) << fatal;
            return metadata;
        }
    };

    const boost::ut::suite<"MetadataSnapshots"> tests = []
    {
        using boost::ut::operator""_test;

        "MetadataSnapshots/MissingCheckpointCreatesRecoverableEmptyFile"_test = []
        {
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(fixture.partition, 1, allocator);
            auto factory = TxnReplicator::TestCommon::TestStateProviderFactory::Create(allocator);
            auto dispatcher = ApiDispatcher::Create(*trace, *factory, allocator);
            auto folder = Common::Path::Combine(Common::Directory::GetCurrentDirectory(), Common::Guid::NewGuid().ToString());
            Common::Directory::Create(folder);
            KFinally([&] { expect(Common::Directory::Delete(folder, true).IsSuccess()); });
            CheckpointManager::SPtr checkpoint;
            expect(ktl::status::succeeded(CheckpointManager::Create(*trace, *dispatcher, KStringView(folder.c_str()),
                KStringView(folder.c_str()), SerializationMode::Native, allocator, checkpoint))) << fatal;
            CheckpointManager::RecoveredMetadata result(std::in_place);
            auto recover = [&] {
                ktl::SyncAwait(checkpoint->RecoverCheckpointAsync(*fixture.manager, result, ktl::CancellationToken::None));
            };
            recover();
            expect(!result);
            recover();
            expect(result && result->empty());
            expect(checkpoint->PrepareCheckpointLSN == FABRIC_AUTO_SEQUENCE_NUMBER);
        };

        "MetadataSnapshots/BackupRestoresActiveAndDelayedDeleteProviders"_test = []
        {
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(fixture.partition, 1, allocator);
            auto factory = TxnReplicator::TestCommon::TestStateProviderFactory::Create(allocator);
            auto dispatcher = ApiDispatcher::Create(*trace, *factory, allocator);
            auto folder = Common::Path::Combine(Common::Directory::GetCurrentDirectory(), Common::Guid::NewGuid().ToString());
            Common::Directory::Create(folder);
            KFinally([&] { expect(Common::Directory::Delete(folder, true).IsSuccess()); });
            KString::SPtr path;
            expect(ktl::status::succeeded(KString::Create(path, allocator, folder.c_str()))) << fatal;
            CheckpointManager::SPtr checkpoint;
            expect(ktl::status::succeeded(CheckpointManager::Create(*trace, *dispatcher, *path, *path,
                SerializationMode::Native, allocator, checkpoint))) << fatal;
            auto active = fixture.Create(L"fabric:/store", 1, MetadataMode::Active);
            auto deleted = fixture.Create(L"fabric:/store/child", 2, MetadataMode::DelayDelete);
            active->CreateLSN = 1;
            deleted->CreateLSN = 2;
            deleted->DeleteLSN = 3;
            expect(fixture.manager->TryAdd(*active->Name, *active)) << fatal;
            expect(fixture.manager->AddDeleted(2, *deleted)) << fatal;
            auto const& token = ktl::CancellationToken::None;
            checkpoint->PrepareCheckpoint(*fixture.manager, 42);
            ktl::SyncAwait(checkpoint->PerformCheckpointAsync(*fixture.manager, token));
            ktl::SyncAwait(checkpoint->CompleteCheckpointAsync(*fixture.manager, token));
            ktl::SyncAwait(checkpoint->BackupCheckpointAsync(*path, token));
            checkpoint->Clean();
            ktl::SyncAwait(checkpoint->RestoreCheckpointAsync(*path, token));

            MetadataManager::SPtr restored;
            expect(ktl::status::succeeded(MetadataManager::Create(*trace, allocator, restored))) << fatal;
            KFinally([&] { restored->Dispose(); });
            CheckpointManager::RecoveredMetadata result;
            ktl::SyncAwait(checkpoint->RecoverCheckpointAsync(*restored, result, token));
            expect(result && result->size() == 2) << fatal;
            expect(checkpoint->PrepareCheckpointLSN == 42);
            expect(restored->ContainsKey(*active->Name));
            Metadata::SPtr delayed;
            expect(restored->TryGetDeletedMetadata(2, delayed) && delayed->DeleteLSN == 3);
            Data::Utilities::Sort<Metadata::SPtr>::QuickSort(false, Comparer::Compare, *result);
            expect((*result)[0]->StateProviderId == 2 && (*result)[1]->StateProviderId == 1);
        };

        "MetadataSnapshots/BlockTableUses32BitCountAndSizes"_test = []
        {
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            CheckpointFileBlocks::SPtr blocks;
            expect(ktl::status::succeeded(CheckpointFileBlocks::Create({0x8000, 0x12345678}, allocator, blocks))) << fatal;
            Data::Utilities::BinaryWriter writer(allocator);
            blocks->Write(writer);
            constexpr unsigned char expected[] = {2, 0, 0, 0, 0, 0x80, 0, 0, 0x78, 0x56, 0x34, 0x12};
            expect(writer.Position == sizeof(expected)) << fatal;
            expect(std::memcmp(writer.GetBuffer(0)->GetBuffer(), expected, sizeof(expected)) == 0);
        };

        "MetadataSnapshots/CopyHeadersPreserveProviderIdAndPayload"_test = []
        {
            using namespace Data::Utilities;
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            constexpr std::int64_t provider = 0x0102030405060708;
            constexpr std::uint8_t header[] = {1, 0, 0, 0, 8, 7, 6, 5, 4, 3, 2, 1};
            auto data = OperationData::Create(allocator);
            KBuffer::SPtr payload;
            expect(KBuffer::Create(3, payload, allocator) == STATUS_SUCCESS) << fatal;
            data->Append(*payload);

            for (auto mode : {SerializationMode::Native, SerializationMode::Managed})
            {
                CopyNamedOperationData::CSPtr copy;
                expect(CopyNamedOperationData::Create(provider, mode, allocator, *data, copy) == STATUS_SUCCESS) << fatal;
                if (mode == SerializationMode::Native)
                {
                    expect(copy->BufferCount == 2 && (*copy)[0]->QuerySize() == sizeof(header)) << fatal;
                    expect(std::memcmp((*copy)[0]->GetBuffer(), header, sizeof(header)) == 0);
                }
                else
                {
                    expect(copy->BufferCount == 3 && (*copy)[0]->QuerySize() == 4 && (*copy)[1]->QuerySize() == 8) << fatal;
                    expect(std::memcmp((*copy)[0]->GetBuffer(), header, 4) == 0);
                    expect(std::memcmp((*copy)[1]->GetBuffer(), header + 4, 8) == 0);
                }
                CopyNamedOperationData::CSPtr restored;
                expect(CopyNamedOperationData::Create(allocator, *copy, restored) == STATUS_SUCCESS) << fatal;
                expect(restored->StateProviderId == provider);
                auto user = restored->UserOperationDataCSPtr;
                expect(user && user->BufferCount == 1) << fatal;
                expect((*user)[0].RawPtr() == payload.RawPtr());
            }
        };

        "MetadataSnapshots/NamedOperationsDistinguishNullFromEmptyPayloads"_test = []
        {
            using namespace Data::Utilities;
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            auto empty = OperationData::Create(allocator);
            constexpr std::int64_t provider = -(1LL << 40);
            for (auto mode : {SerializationMode::Native, SerializationMode::Managed})
            {
                for (bool isNull : {false, true})
                {
                    NamedOperationData::CSPtr data;
                    expect(NamedOperationData::Create(provider, mode, allocator, isNull ? nullptr : empty.RawPtr(),
                        data) == STATUS_SUCCESS) << fatal;
                    expect(data->BufferCount == 1) << fatal;
                    expect((*data)[0]->QuerySize() == (mode == SerializationMode::Native ? 16u : 13u));
                    NamedOperationData::CSPtr restored;
                    expect(NamedOperationData::Create(allocator, data.RawPtr(), restored) == STATUS_SUCCESS) << fatal;
                    expect(restored->StateProviderId == provider);
                    auto user = restored->UserOperationDataCSPtr;
                    expect(isNull ? !user : user && user->BufferCount == 0);
                }
            }
        };

        "MetadataSnapshots/CheckpointEnumeratorOwnsBlocksAfterFileRelease"_test = []
        {
            using namespace Data::Utilities;
            SnapshotFixture fixture;
            auto& allocator = fixture.system->NonPagedAllocator();
            auto trace = PartitionedReplicaId::Create(KGuid(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11), 1, allocator);
            auto folder = Common::Path::Combine(Common::Directory::GetCurrentDirectory(), Common::Guid::NewGuid().ToString());
            Common::Directory::Create(folder);
            KFinally([&] { expect(Common::Directory::Delete(folder, true).IsSuccess()); });
            KUri::CSPtr name;
            KString::SPtr type;
            expect(ktl::status::succeeded(KUri::Create(KUriView(L"fabric:/checkpoint"), allocator, name))) << fatal;
            expect(ktl::status::succeeded(KString::Create(type, allocator, L"TestStateProvider"))) << fatal;
            auto parameters = OperationData::Create(allocator);
            KBuffer::SPtr payload;
            expect(ktl::status::succeeded(KBuffer::Create(32 * 1024, payload, allocator))) << fatal;
            std::memset(payload->GetBuffer(), 0x5a, payload->QuerySize());
            parameters->Append(*payload);
            SerializableMetadata::CSPtr first, second;
            constexpr std::int64_t parent = (1LL << 40) + 5;
            expect(ktl::status::succeeded(SerializableMetadata::Create(*name, *type, parent, 0, 10, -1, MetadataMode::Active,
                allocator, parameters.RawPtr(), first))) << fatal;
            expect(ktl::status::succeeded(SerializableMetadata::Create(*name, *type, 3, parent, 3, 7, MetadataMode::DelayDelete,
                allocator, nullptr, second))) << fatal;
            std::array records{first, second};
            for (auto mode : {SerializationMode::Native, SerializationMode::Managed})
            {
                auto path = Common::Path::Combine(folder, mode == SerializationMode::Native ? L"native.cpt" : L"managed.cpt");
                KWString fileName(allocator, path.c_str());
                CheckpointFile::SPtr file;
                expect(ktl::status::succeeded(CheckpointFile::Create(*trace, fileName, allocator, file))) << fatal;
                auto const& token = ktl::CancellationToken::None;
                ktl::SyncAwait(file->WriteAsync(records, mode, false, 42, token));
                ktl::SyncAwait(file->ReadAsync(token));
                auto reader = file->GetAsyncEnumerator();
                file.Reset();
                KFinally([&] { ktl::SyncAwait(reader->CloseAsync()); });
                SerializableMetadata::CSPtr item;
                expect(ktl::SyncAwait(reader->GetNextAsync(token, item)) == STATUS_SUCCESS) << fatal;
                expect(item->StateProviderId == parent && item->InitializationParameters &&
                    item->InitializationParameters->BufferCount == 1) << fatal;
                expect((*item->InitializationParameters)[0]->QuerySize() == payload->QuerySize());
                expect(ktl::SyncAwait(reader->GetNextAsync(token, item)) == STATUS_SUCCESS) << fatal;
                expect(item->StateProviderId == 3 && item->ParentStateProviderId == parent && item->DeleteLSN == 7);
                expect(ktl::SyncAwait(reader->GetNextAsync(token, item)) == STATUS_NOT_FOUND);
            }
        };

        "MetadataSnapshots/FiltersTransientCreatesButKeepsPendingDeletesActive"_test = []
        {
            SnapshotFixture fixture;
            auto active = fixture.Create(L"fabric:/active", 2, MetadataMode::Active);
            active->TransientDelete = true;
            auto pending = fixture.Create(L"fabric:/pending", 1, MetadataMode::Active, true);
            expect(fixture.manager->TryAdd(*pending->Name, *pending)) << fatal;
            expect(fixture.manager->TryAdd(*active->Name, *active)) << fatal;

            std::vector<Metadata::CSPtr> snapshot;
            expect(ktl::status::succeeded(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::All, snapshot))) << fatal;
            expect(snapshot.size() == 2);
            expect(ktl::status::succeeded(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Active, snapshot))) << fatal;
            expect(snapshot.size() == 1 && snapshot[0].RawPtr() == active.RawPtr());
            expect(ktl::status::succeeded(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Transient, snapshot))) << fatal;
            expect(snapshot.size() == 1 && snapshot[0].RawPtr() == pending.RawPtr());
            pending->TransientCreate = false;
            expect(ktl::status::succeeded(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Transient, snapshot))) << fatal;
            expect(snapshot.empty());
        };

        "MetadataSnapshots/DeletedSnapshotsRetainOrderedProvidersAfterManagerRelease"_test = []
        {
            SnapshotFixture fixture;
            expect(fixture.manager->AddDeleted(9, *fixture.Create(L"fabric:/deleted", 9, MetadataMode::DelayDelete))) << fatal;
            expect(fixture.manager->AddDeleted(4, *fixture.Create(L"fabric:/stale", 4, MetadataMode::FalseProgress))) << fatal;
            std::vector<Metadata::SPtr> writable;
            std::vector<Metadata::CSPtr> snapshot;
            expect(ktl::status::succeeded(fixture.manager->GetDeletedMetadataArray(writable))) << fatal;
            expect(ktl::status::succeeded(fixture.manager->GetDeletedConstMetadataArray(snapshot))) << fatal;
            fixture.manager->Dispose();
            fixture.manager.Reset();

            expect(writable.size() == 2 && snapshot.size() == 2) << fatal;
            expect(writable[0]->StateProviderId == 4 && writable[1]->StateProviderId == 9);
            writable[0]->DeleteLSN = 42;
            writable.clear();
            expect(snapshot[0]->DeleteLSN == 42 && snapshot[1]->StateProviderId == 9);
        };

        "MetadataSnapshots/ChildrenStayInInsertionOrderUntilParentRemoval"_test = []
        {
            SnapshotFixture fixture;
            auto first = fixture.Create(L"fabric:/parent/z", 9, MetadataMode::Active);
            auto second = fixture.Create(L"fabric:/parent/a", 4, MetadataMode::Active);
            auto nested = fixture.Create(L"fabric:/parent/z/child", 7, MetadataMode::Active);
            auto& manager = *fixture.manager;
            manager.AddChild(9, *nested);
            manager.AddChild(1, *first);
            manager.AddChild(1, *second);

            KSharedArray<TxnReplicator::IStateProvider2::SPtr>::SPtr providers;
            expect(manager.GetChildren(1, providers)) << fatal;
            expect(providers->Count() == 2) << fatal;
            expect((*providers)[0].RawPtr() == first->StateProvider.RawPtr());
            expect((*providers)[1].RawPtr() == second->StateProvider.RawPtr());

            std::vector<Metadata::SPtr> children;
            expect(manager.GetChildrenMetadata(1, children) && children.size() == 2);
            expect(manager.TryRemoveParent(1, children)) << fatal;
            expect(!manager.GetChildren(1, providers) && !providers);
            expect(!manager.TryRemoveParent(1, children));
            expect(children.size() == 2 && children[0].RawPtr() == first.RawPtr() &&
                children[1].RawPtr() == second.RawPtr());
            expect(manager.TryRemoveParent(9, children)) << fatal;
            expect(children.size() == 1 && children[0].RawPtr() == nested.RawPtr());
        };
    };
}
