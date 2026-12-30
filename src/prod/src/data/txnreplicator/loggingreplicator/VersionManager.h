// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <map>
#include <shared_mutex>
#include "Common/Atomics.h"
#include "data/utilities/CollectionTypes.h"
#include "../common/CompletionTask.h"
#include "../common/EnumerationCompletionResult.h"
#include "../common/TryRemoveVersionResult.h"
#include "../common/IVersionProvider.h"
#include "../common/IVersionManager.h"
#include "../common/ITransactionVersionManager.h"
#include "../common/ILoggingReplicatorToVersionManager.h"
#include "../common/IInternalVersionManager.h"
#include "NotificationKey.h"
#include "NotificationKeyComparer.h"

namespace Data
{
    namespace LoggingReplicator
    {
        class VersionManager
            : public TxnReplicator::IInternalVersionManager
            , public KObject<VersionManager>
            , public KShared<VersionManager>
        {
            K_FORCE_SHARED(VersionManager)
            K_SHARED_INTERFACE_IMP(IInternalVersionManager)
            K_SHARED_INTERFACE_IMP(ITransactionVersionManager)
            K_SHARED_INTERFACE_IMP(ILoggingReplicatorToVersionManager)
            K_SHARED_INTERFACE_IMP(IVersionManager)

        public:
            static SPtr Create(/* [in] */ KAllocator & allocator);

            void Initialize(/* [in] */ TxnReplicator::IVersionProvider & versionProvider) override;

            void Reuse() override;

            void UpdateDispatchingBarrierTask(/* [in] */ TxnReplicator::CompletionTask & barrierTask) override;

            ktl::Awaitable<ktl::StatusCode> TryRemoveCheckpointAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLsnToBeRemoved,
                /* [in] */ FABRIC_SEQUENCE_NUMBER nextCheckpointLsn) noexcept override;

            ktl::StatusCode TryRemoveVersion(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ FABRIC_SEQUENCE_NUMBER commitLsn,
                /* [in] */ FABRIC_SEQUENCE_NUMBER nextCommitLsn,
                /* [out] */ TxnReplicator::TryRemoveVersionResult::SPtr & result) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RegisterAsync(/* [out] */ FABRIC_SEQUENCE_NUMBER & vsn) noexcept override;

            ktl::StatusCode UnRegister(/* [in] */ FABRIC_SEQUENCE_NUMBER visibilityVersionNumber) noexcept override;

        public: // Test only methods.
            bool Test_VerifyState(
                /* [in] */ std::int32_t versionCount,
                /* [in] */ std::int32_t notificationCount,
                /* [in] */ std::int32_t registeredNotificationsCount);

        private: // Private methods.
            struct Readers
            {
                size_t count;
                ktl::AwaitableCompletionSource<std::int64_t>::SPtr removed;
            };
            using Versions = std::map<std::int64_t, Readers>;
            Versions::const_iterator FirstBlockingReader(std::int64_t version, std::int64_t nextVersion) const;

            ktl::Task ProcessNotificationTask(
                /* [in] */ ktl::AwaitableCompletionSource<std::int64_t> & acs,
                /* [in] */ NotificationKey & key);

        private: // Private variables
            Versions versions_;
            std::shared_mutex versionListLock_;
            Utilities::ThreadSafeSPtrCache<TxnReplicator::CompletionTask> lastDispatchingBarrier_;

            Utilities::ConcurrentDictionary<NotificationKey::SPtr, std::uint8_t>::SPtr registeredNotifications_;

            KWeakRef<TxnReplicator::IVersionProvider>::SPtr versionProviderSPtr_ = nullptr;
        };
    }
}
