// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        // 
        // KTL Log Manager class
        // Handles TransactionalReplicator communication with KTLLog
        //
        class KLogManager final 
            : public LogManager
        {
            K_FORCE_SHARED(KLogManager)

        public:

            static KLogManager::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders const & runtimeFolders,
                /* [in] */ Data::Log::LogManager & appHostLogManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> CreateCopyLogAsync(
                /* [in] */ TxnReplicator::Epoch const startingEpoch,
                /* [in] */ std::int64_t startingLsn,
                /* [out] */ LogRecordLib::IndexingLogRecord::SPtr & newHead) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() override;

            ktl::Awaitable<ktl::StatusCode> RenameCopyLogAtomicallyAsync() override;

            ktl::Awaitable<ktl::StatusCode> InitializeAsync(/* [in] */ KString const & dedicatedLogPath) override;

            void Dispose() override;

            __declspec(property(get = get_PhysicalLogHandle)) Data::Log::IPhysicalLogHandle::SPtr & PhysicalLogHandle;
            Data::Log::IPhysicalLogHandle::SPtr & get_PhysicalLogHandle()
            {
                return physicalLogHandle_;
            }

        protected:

            ktl::Awaitable<ktl::StatusCode> CreateLogFileAsync(
                /* [in] */ bool createNew,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Data::Log::ILogicalLog::SPtr & result) override;

        private:

            static ktl::StatusCode StringToGuid(
                /* [in] */ std::wstring const & string,
                /* [out] */ KGuid& guid
                );

            static Common::Guid ToCommonGuid(KGuid & g)
            {
                return Common::Guid(g);
            }

            KLogManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders const & runtimeFolders,
                /* [in] */ Data::Log::LogManager & appHostLogManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient);

            ktl::Awaitable<void> DeleteLogFileAsync(
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogHandleAsync();

            void InitializeLogSuffix();

            void DisposeHandles() noexcept;

            TxnReplicator::IRuntimeFolders::CSPtr runtimeFolders_;

            Data::Log::LogManager::SPtr dataLogManager_;
            Data::Log::ILogManagerHandle::SPtr dataLogManagerHandle_;
            Data::Log::IPhysicalLogHandle::SPtr physicalLogHandle_;

            KString::SPtr logicalLogFileSuffix_;

            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            TxnReplicator::SLInternalSettingsSPtr const ktlLoggerSharedLogConfig_;

            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;
        };
    }
}
