#include "data/txnreplicator/statemanager/ManagerTypes.h"
#include "data/txnreplicator/testcommon/ProviderTestTypes.h"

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
            expect(NT_SUCCESS(KtlSystem::Initialize(FALSE, &system))) << fatal;
            auto& allocator = system->NonPagedAllocator();
            partition.CreateNew();
            auto trace = Data::Utilities::PartitionedReplicaId::Create(partition, 1, allocator);
            expect(NT_SUCCESS(MetadataManager::Create(*trace, allocator, manager))) << fatal;
        }

        ~SnapshotFixture()
        {
            manager.Reset();
            system->Shutdown();
        }

        Metadata::SPtr Create(LPCWSTR uri, LONG64 id, MetadataMode::Enum mode, bool transient = false)
        {
            auto& allocator = system->NonPagedAllocator();
            KUri::CSPtr name;
            KString::SPtr type;
            expect(NT_SUCCESS(KUri::Create(KUriView(uri), allocator, name))) << fatal;
            expect(NT_SUCCESS(KString::Create(type, allocator, L"TestStateProvider"))) << fatal;
            FactoryArguments args(*name, id, *type, partition, 1);
            auto provider = TxnReplicator::TestCommon::TestStateProvider::Create(args, allocator);
            Metadata::SPtr metadata;
            expect(NT_SUCCESS(Metadata::Create(*name, *type, *provider, nullptr, id, 0,
                mode, transient, allocator, metadata))) << fatal;
            return metadata;
        }
    };

    const boost::ut::suite<"MetadataSnapshots"> tests = []
    {
        using boost::ut::operator""_test;

        "MetadataSnapshots/FiltersTransientCreatesButKeepsPendingDeletesActive"_test = []
        {
            SnapshotFixture fixture;
            auto active = fixture.Create(L"fabric:/active", 2, MetadataMode::Active);
            active->TransientDelete = true;
            auto pending = fixture.Create(L"fabric:/pending", 1, MetadataMode::Active, true);
            expect(fixture.manager->TryAdd(*pending->Name, *pending)) << fatal;
            expect(fixture.manager->TryAdd(*active->Name, *active)) << fatal;

            std::vector<Metadata::CSPtr> snapshot;
            expect(NT_SUCCESS(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::All, snapshot))) << fatal;
            expect(snapshot.size() == 2);
            expect(NT_SUCCESS(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Active, snapshot))) << fatal;
            expect(snapshot.size() == 1 && snapshot[0].RawPtr() == active.RawPtr());
            expect(NT_SUCCESS(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Transient, snapshot))) << fatal;
            expect(snapshot.size() == 1 && snapshot[0].RawPtr() == pending.RawPtr());
            pending->TransientCreate = false;
            expect(NT_SUCCESS(fixture.manager->GetInMemoryMetadataArray(StateProviderFilterMode::Transient, snapshot))) << fatal;
            expect(snapshot.empty());
        };

        "MetadataSnapshots/DeletedSnapshotsRetainOrderedProvidersAfterManagerRelease"_test = []
        {
            SnapshotFixture fixture;
            expect(fixture.manager->AddDeleted(9, *fixture.Create(L"fabric:/deleted", 9, MetadataMode::DelayDelete))) << fatal;
            expect(fixture.manager->AddDeleted(4, *fixture.Create(L"fabric:/stale", 4, MetadataMode::FalseProgress))) << fatal;
            std::vector<Metadata::SPtr> writable;
            std::vector<Metadata::CSPtr> snapshot;
            expect(NT_SUCCESS(fixture.manager->GetDeletedMetadataArray(writable))) << fatal;
            expect(NT_SUCCESS(fixture.manager->GetDeletedConstMetadataArray(snapshot))) << fatal;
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
