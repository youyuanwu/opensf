#include "data/tstore/StoreTestTypes.h"

import boost.ut;
import opensf.common.tracing;

namespace
{
    using namespace TStoreTests;

    struct MergeStore : TStoreTestBase<int, int, IntComparer, TestStateSerializer<int>, TestStateSerializer<int>>
    {
        MergeStore()
        {
            Setup();
            Store->ConsolidationManagerSPtr->NumberOfDeltasToBeConsolidated = 1;
        }

        ~MergeStore() { Cleanup(); }

        void Add(int key, int value)
        {
            auto tx = CreateWriteTransaction();
            SyncAwait(Store->AddAsync(*tx->StoreTransactionSPtr, key, value, DefaultTimeout, CancellationToken::None));
            SyncAwait(tx->CommitAsync());
        }

        void Remove(int key)
        {
            auto tx = CreateWriteTransaction();
            boost::ut::expect(SyncAwait(Store->ConditionalRemoveAsync(*tx->StoreTransactionSPtr,
                key, DefaultTimeout, CancellationToken::None))) << boost::ut::fatal;
            SyncAwait(tx->CommitAsync());
        }
    };

    const boost::ut::suite<"StoreMerge"> tests = []
    {
        using boost::ut::expect;
        using boost::ut::fatal;
        using boost::ut::operator""_test;

        "StoreMerge/BackgroundFileCountMergePreservesLatestValuesAcrossRecovery"_test = []
        {
            MergeStore fixture;
            fixture.Store->MergeHelperSPtr->CurrentMergePolicy = MergePolicy::FileCount;
            fixture.Store->MergeHelperSPtr->FileCountMergeConfigurationSPtr->FileCountMergeThreshold = 3;
            fixture.Add(1, 10);
            fixture.Checkpoint();
            fixture.Add(2, 20);
            fixture.Checkpoint();
            expect(fixture.Store->CurrentMetadataTableSPtr->Table->Count == 2);
            {
                auto tx = fixture.CreateWriteTransaction();
                expect(SyncAwait(fixture.Store->ConditionalUpdateAsync(*tx->StoreTransactionSPtr,
                    1, 30, fixture.DefaultTimeout, CancellationToken::None))) << fatal;
                SyncAwait(tx->CommitAsync());
            }
            fixture.Checkpoint();
            expect(fixture.Store->CurrentMetadataTableSPtr->Table->Count == 1);
            SyncAwait(fixture.CloseAndReOpenStoreAsync());
            expect(fixture.Store->Count == 2);
            SyncAwait(fixture.VerifyKeyExistsAsync(*fixture.Store, 1, 0, 30));
            SyncAwait(fixture.VerifyKeyExistsAsync(*fixture.Store, 2, 0, 20));
        };

        "StoreMerge/AllDeletedMergeRetiresInputsWithoutReplacement"_test = []
        {
            MergeStore fixture;
            fixture.Store->EnableBackgroundConsolidation = false;
            fixture.Store->MergeHelperSPtr->CurrentMergePolicy =
                static_cast<MergePolicy>(MergePolicy::InvalidEntries | MergePolicy::DeletedEntries);
            fixture.Store->MergeHelperSPtr->MergeFilesCountThreshold = 2;
            fixture.Add(1, 10);
            fixture.Checkpoint();
            expect(fixture.Store->CurrentMetadataTableSPtr->Table->Count == 1);
            fixture.Remove(1);
            fixture.Checkpoint();
            expect(fixture.Store->CurrentMetadataTableSPtr->Table->Count == 0);
            SyncAwait(fixture.CloseAndReOpenStoreAsync());
            expect(fixture.Store->Count == 0);
        };

        "StoreMerge/PartialMergeKeepsDeletionForOlderUnmergedFile"_test = []
        {
            MergeStore fixture;
            fixture.Store->EnableBackgroundConsolidation = false;
            fixture.Store->MergeHelperSPtr->CurrentMergePolicy = MergePolicy::DeletedEntries;
            fixture.Store->MergeHelperSPtr->MergeFilesCountThreshold = 1;
            fixture.Add(1, 10);
            fixture.Checkpoint();
            fixture.Add(2, 20);
            fixture.Checkpoint();
            fixture.Remove(1);
            fixture.Checkpoint();
            expect(fixture.Store->CurrentMetadataTableSPtr->Table->Count == 3);

            {
                auto helper = fixture.Store->MergeHelperSPtr;
                auto table = fixture.Store->CurrentMetadataTableSPtr;
                auto ids = helper->GetMergeList(*table);
                expect(ids.size() == 1);
                helper->MergeFilesCountThreshold = 3;
                expect(!SyncAwait(helper->ShouldMerge(*table, ids)) && ids.empty());
                helper->CurrentMergePolicy = static_cast<MergePolicy>(MergePolicy::DeletedEntries | MergePolicy::SizeOnDisk);
                helper->SizeOnDiskThreshold = 1;
                expect(SyncAwait(helper->ShouldMerge(*table, ids)) && ids.size() == 3) << fatal;
                auto files = table->Table->GetEnumerator();
                for (auto id : ids)
                {
                    expect(files->MoveNext() && files->Current().Key == id);
                }
            }
            SyncAwait(fixture.CloseAndReOpenStoreAsync());
            SyncAwait(fixture.VerifyKeyDoesNotExistAsync(*fixture.Store, 1));
            SyncAwait(fixture.VerifyKeyExistsAsync(*fixture.Store, 2, 0, 20));
        };
    };
}
