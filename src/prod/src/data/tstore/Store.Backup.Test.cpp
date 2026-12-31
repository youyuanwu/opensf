// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

#define ALLOC_TAG 'lsTP'

namespace TStoreTests
{
    using namespace ktl;
    using namespace Data::Utilities;

    class StoreBackupTest : public TStoreTestBase<int, int, IntComparer, TestStateSerializer<int>, TestStateSerializer<int>>
    {
    public:

        StoreBackupTest()
        {
            Setup();
            backupDirectorySPtr = CreateBackupFolderNameString(GetAllocator());

            // Clear out the Backup directory.
            if (Common::Directory::Exists(backupDirectorySPtr->operator wchar_t const *()))
            {
                Common::Directory::Delete(backupDirectorySPtr->operator wchar_t const *(), true);
            }

            // Create an empty Backup directory.
            Common::Directory::Create(backupDirectorySPtr->operator wchar_t const *());
        }

        ~StoreBackupTest()
        {
            // Clear out the Backup directory.
            if (Common::Directory::Exists(backupDirectorySPtr->operator wchar_t const *()))
            {
                Common::Directory::Delete(backupDirectorySPtr->operator wchar_t const *(), true);
            }

            backupDirectorySPtr = nullptr;
            Cleanup();
        }

        KString::SPtr CreateBackupFolderNameString(/* [in] */ KAllocator & allocator)
        {
            KString::SPtr backupDirectory;

            auto const currentDirectory = Common::Directory::GetCurrentDirectory();

#if !defined(PLATFORM_UNIX)
            ktl::StatusCode status = KString::Create(backupDirectory, allocator, L"\\??\\");
#else
            ktl::StatusCode status = KString::Create(backupDirectory, allocator, L"");
#endif
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            bool concatSuccess = backupDirectory->Concat(currentDirectory.c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            concatSuccess = backupDirectory->Concat(Common::Path::GetPathSeparatorWstr().c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            concatSuccess = backupDirectory->Concat(L"Backup");
            CODING_ERROR_ASSERT(concatSuccess);

            return backupDirectory.RawPtr();
        }

        ktl::Awaitable<void> PerformBackupAsync(/* [in] */ KString & backupDirectory)
        {
            // Ensure the Backup directory exists.
            if (!Common::Directory::Exists(backupDirectory.operator wchar_t const *()))
            {
                Common::ErrorCode errorCode = Common::Directory::Create2(backupDirectory.operator wchar_t const *());
                if (errorCode.IsSuccess() == false)
                {
                    throw ktl::Exception(errorCode.ToHResult());
                }
            }

            // Perform a checkpoint first, to ensure we have all store state on disk.
            co_await CheckpointAsync(*Store);

            // Perform the actual backup.
            co_await Store->BackupCheckpointAsync(backupDirectory, CancellationToken::None);
            co_return;
        }

        ktl::Awaitable<void> RestoreFromBackupAsync(/* [in] */ KString & backupDirectory)
        {
            // Remove all state from this store, in preparation for the Restore.
            co_await Store->ChangeRoleAsync(FABRIC_REPLICA_ROLE_NONE, CancellationToken::None);
            co_await Store->RemoveStateAsync(CancellationToken::None);

            // Close and re-open the store.
            co_await RemoveStateAndReopenStoreAsync();
            // Restore from Backup.
            co_await Store->RestoreCheckpointAsync(backupDirectory, CancellationToken::None);
            co_await Store->RecoverCheckpointAsync(CancellationToken::None);
            co_return;
        }

        KString::SPtr ToString(/* [in] */ std::uint32_t seed)
        {
            KString::SPtr value;
            auto str = Common::wformatString("{0}", seed);
            auto status = KString::Create(value, GetAllocator(), str.c_str());
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            return value;
        }

        Common::CommonConfig config; // load the config object as it's needed for the tracing to work
        KString::SPtr backupDirectorySPtr;

#pragma region test functions
    public:
        ktl::Awaitable<void> Backup_NoState_Test()
        {
            co_await PerformBackupAsync(*backupDirectorySPtr);
            co_await RestoreFromBackupAsync(*backupDirectorySPtr);
            VerifyCount(0);
            co_return;
        }

        ktl::Awaitable<void> Backup_1000Add_Test()
        {
            {
                WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                for (int i = 0; i < 1000; i++)
                {
                    co_await Store->AddAsync(*tx->StoreTransactionSPtr, i, i, Common::TimeSpan::MaxValue, CancellationToken::None);
                }

                co_await tx->CommitAsync();
            }

            co_await PerformBackupAsync(*backupDirectorySPtr);
            co_await RestoreFromBackupAsync(*backupDirectorySPtr);
            VerifyCount(1000);

            {
                WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                for (int i = 0; i < 1000; i++)
                {
                    co_await VerifyKeyExistsAsync(*Store, i, -1, i);
                }

                co_await tx->CommitAsync();
            }
            co_return;
        }

        ktl::Awaitable<void> Backup_1000Add500Remove_Test()
        {
            for (int i = 0; i < 1000; i++)
            {
                {
                    WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                    co_await Store->AddAsync(*tx->StoreTransactionSPtr, i, i, DefaultTimeout, CancellationToken::None);
                    co_await tx->CommitAsync();
                }

                if (i % 2 == 0)
                {
                    {
                        WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                        co_await Store->ConditionalRemoveAsync(*tx->StoreTransactionSPtr, i, DefaultTimeout, CancellationToken::None);
                        co_await tx->CommitAsync();
                    }
                }
            }

            co_await PerformBackupAsync(*backupDirectorySPtr);
            co_await RestoreFromBackupAsync(*backupDirectorySPtr);
            VerifyCount(500);

            {
                WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                for (int i = 0; i < 1000; i++)
                {
                    if (i % 2 == 0)
                    {
                        co_await VerifyKeyDoesNotExistAsync(*Store, i);
                    }
                    else
                    {
                        co_await VerifyKeyExistsAsync(*Store, i, -1, i);
                    }
                }

                co_await tx->AbortAsync();
            }
            co_return;
        }

        ktl::Awaitable<void> Backup_MultipleCheckpoints_Test()
        {
            for (int i = 0; i < 1000; i++)
            {
                {
                    WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                    co_await Store->AddAsync(*tx->StoreTransactionSPtr, i, i, Common::TimeSpan::MaxValue, CancellationToken::None);
                    co_await tx->CommitAsync();
                }

                if (i % 100 == 0)
                {
                    co_await CheckpointAsync(*Store);
                }
            }

            co_await PerformBackupAsync(*backupDirectorySPtr);
            co_await RestoreFromBackupAsync(*backupDirectorySPtr);
            VerifyCount(1000);

            {
                WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                for (int i = 0; i < 1000; i++)
                {
                    co_await VerifyKeyExistsAsync(*Store, i, -1, i);
                }

                co_await tx->AbortAsync();
            }
            co_return;
        }

        ktl::Awaitable<void> Backup_MultipleBackups_Test()
        {
            for (int i = 1; i <= 1000; i++)
            {
                {
                    WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                    co_await Store->AddAsync(*tx->StoreTransactionSPtr, i, i, DefaultTimeout, CancellationToken::None);
                    co_await tx->CommitAsync();
                }

                if (i % 100 == 0)
                {
                    KString::SPtr backupSPtr;
                    ktl::StatusCode status = KString::Create(backupSPtr, GetAllocator(), *backupDirectorySPtr);
                    CODING_ERROR_ASSERT(ktl::status::succeeded(status));
                    auto concatSuccess = backupSPtr->Concat(Common::Path::GetPathSeparatorWstr().c_str());
                    CODING_ERROR_ASSERT(concatSuccess);
                    concatSuccess = backupSPtr->Concat(*ToString(i));
                    CODING_ERROR_ASSERT(concatSuccess);

                    co_await PerformBackupAsync(*backupSPtr);
                }
            }

            for (int backupId = 100; backupId <= 1000; backupId += 100)
            {
                KString::SPtr backupSPtr;
                ktl::StatusCode status = KString::Create(backupSPtr, GetAllocator(), *backupDirectorySPtr);
                CODING_ERROR_ASSERT(ktl::status::succeeded(status));
                auto concatSuccess = backupSPtr->Concat(Common::Path::GetPathSeparatorWstr().c_str());
                CODING_ERROR_ASSERT(concatSuccess);
                concatSuccess = backupSPtr->Concat(*ToString(backupId));
                CODING_ERROR_ASSERT(concatSuccess);
                co_await RestoreFromBackupAsync(*backupSPtr);
                VerifyCount(backupId);

                {
                    WriteTransaction<int, int>::SPtr tx = CreateWriteTransaction();
                    for (int i = 1; i <= backupId; i++)
                    {
                        co_await VerifyKeyExistsAsync(*Store, i, -1, i);
                    }

                    co_await tx->AbortAsync();
                }
            }
            co_return;
        }
    #pragma endregion
    };

    namespace StoreBackupTestSuite
    {
    struct Cases : StoreBackupTest
    {
        void Backup_NoState();
        void Backup_1000Add();
        void Backup_1000Add500Remove();
        void Backup_MultipleCheckpoints();
        void Backup_MultipleBackups();
    };

    void Cases::Backup_NoState()
    {
        SyncAwait(Backup_NoState_Test());
    }

    void Cases::Backup_1000Add()
    {
        SyncAwait(Backup_1000Add_Test());
    }

    void Cases::Backup_1000Add500Remove()
    {
        SyncAwait(Backup_1000Add500Remove_Test());
    }

    void Cases::Backup_MultipleCheckpoints()
    {
        SyncAwait(Backup_MultipleCheckpoints_Test());
    }

    void Cases::Backup_MultipleBackups()
    {
        SyncAwait(Backup_MultipleBackups_Test());
    }

    static const boost::ut::suite<"StoreBackupTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "StoreBackupTestSuite/Backup_NoState"_test = [] { Cases().Backup_NoState(); };
        "StoreBackupTestSuite/Backup_1000Add"_test = [] { Cases().Backup_1000Add(); };
        "StoreBackupTestSuite/Backup_1000Add500Remove"_test = [] { Cases().Backup_1000Add500Remove(); };
        "StoreBackupTestSuite/Backup_MultipleCheckpoints"_test = [] { Cases().Backup_MultipleCheckpoints(); };
        "StoreBackupTestSuite/Backup_MultipleBackups"_test = [] { Cases().Backup_MultipleBackups(); };
    };
    }
}
