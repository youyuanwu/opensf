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
                    KAllocator& allocator,
                    LockManager::SPtr& result);

            ktl::Awaitable<void> OpenAsync() noexcept;
            ktl::Awaitable<void> CloseAsync() noexcept;

            ktl::Awaitable<void> AcquirePrimeLockAsync(
                LockMode::Enum lockMode,
                Common::TimeSpan timeout
            /*, ktl::CancellationToken*/);

            void ReleasePrimeLock(
                LockMode::Enum lockMode);

            ktl::Awaitable<KSharedPtr<LockControlBlock>> AcquireLockAsync(
                std::int64_t owner,
                std::uint64_t resourceNameHash,
                LockMode::Enum mode,
                Common::TimeSpan timeout);

            UnlockStatus::Enum ReleaseLock(LockControlBlock& acquiredLock);

            bool ExpireLock(LockControlBlock& lockControlBlockSPtr);

            bool IsShared(LockMode::Enum mode);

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
                LockMode::Enum modeRequested,
                LockMode::Enum modeGranted);

            LockMode::Enum ConvertToMaxLockMode(
                LockMode::Enum modeRequested,
                LockMode::Enum modeGranted);

            void RecomputeLockGrantees(
                LockHashValue& lockHashValue,
                LockControlBlock & releasedLockControlBlock,
                bool isExpired);

            void ClearLocks(std::uint32_t lockHashTableIndex);
            ktl::Task ClearLocksInBackground(std::uint32_t lockHashTableIndex);

            void ValidateLockResourceControlBlock(
                LockResourceControlBlock & lockResourceControlBlock,
                LockControlBlock & releasedLock);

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
