// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <array>
#include <atomic>
#include "ReaderWriterAsyncLock.h"

namespace Data
{
    namespace Utilities
    {
        class ILock;
        class LockManager : public KAsyncServiceBase
        {
            K_FORCE_SHARED(LockManager);

        public:
            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ LockManager::SPtr& result);

            ktl::Awaitable<void> OpenAsync() noexcept;
            ktl::Awaitable<void> CloseAsync() noexcept;

            ktl::Awaitable<void> AcquirePrimeLockAsync(
                /* [in] */ LockMode::Enum lockMode,
                /* [in] */ Common::TimeSpan timeout
            /*, ktl::CancellationToken*/);

            void ReleasePrimeLock(
                /* [in] */ LockMode::Enum lockMode);

            ktl::Awaitable<KSharedPtr<LockControlBlock>> AcquireLockAsync(
                /* [in] */ std::int64_t owner,
                /* [in] */ std::uint64_t resourceNameHash,
                /* [in] */ LockMode::Enum mode,
                /* [in] */ Common::TimeSpan timeout);

            UnlockStatus::Enum ReleaseLock(/* [in] */ LockControlBlock& acquiredLock);

            bool ExpireLock(/* [in] */ LockControlBlock& lockControlBlockSPtr);

            bool IsShared(/* [in] */ LockMode::Enum mode);

        protected:
            void OnServiceOpen() override;
            void OnServiceClose() override;

        private:
            ktl::Task OnServiceOpenAsync() noexcept;
            ktl::Task OnServiceCloseAsync() noexcept;

            __declspec(property(get = get_IsOpen)) bool IsOpen;
            bool get_IsOpen()
            {
                return status_;
            }

        private:
            void Open();
            void Close();

            bool IsCompatible(
                /* [in] */ LockMode::Enum modeRequested,
                /* [in] */ LockMode::Enum modeGranted);

            LockMode::Enum ConvertToMaxLockMode(
                /* [in] */ LockMode::Enum modeRequested,
                /* [in] */ LockMode::Enum modeGranted);

            void RecomputeLockGrantees(
                /* [in] */ LockHashValue& lockHashValue,
                /* [in] */ LockControlBlock & releasedLockControlBlock,
                /* [in] */ bool isExpired);

            void ClearLocks(/* [in] */ std::uint32_t lockHashTableIndex);
            ktl::Task ClearLocksInBackground(/* [in] */ std::uint32_t lockHashTableIndex);

            void ValidateLockResourceControlBlock(
                /* [in] */ LockResourceControlBlock & lockResourceControlBlock,
                /* [in] */ LockControlBlock & releasedLock);

            static constexpr std::uint32_t lockHashTableCount_ = 12;
            ReaderWriterAsyncLock::SPtr tableLockSPtr_;
            std::array<std::atomic<bool>, lockHashTableCount_> lockReleasedCleanupInProgress_{};
            std::array<LockHashTable::SPtr, lockHashTableCount_> lockHashTables_;
            bool status_ = false;
            //
            // Minimum numbers of entries in the hash table whose locks can be cleared.
            //
            static constexpr std::uint32_t clearLocksThreshold_ = 128;
        };
    }
}
