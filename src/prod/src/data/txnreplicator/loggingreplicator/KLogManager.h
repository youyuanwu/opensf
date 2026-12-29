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
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders const & runtimeFolders,
                Data::Log::LogManager & appHostLogManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> CreateCopyLogAsync(
                TxnReplicator::Epoch const startingEpoch,
                std::int64_t startingLsn,
                LogRecordLib::IndexingLogRecord::SPtr & newHead) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() override;

            ktl::Awaitable<ktl::StatusCode> RenameCopyLogAtomicallyAsync() override;

            ktl::Awaitable<ktl::StatusCode> InitializeAsync(KString const & dedicatedLogPath) override;

            void Dispose() override;

            __declspec(property(get = get_PhysicalLogHandle)) Data::Log::IPhysicalLogHandle::SPtr & PhysicalLogHandle;
            Data::Log::IPhysicalLogHandle::SPtr & get_PhysicalLogHandle()
            {
                return physicalLogHandle_;
            }

        protected:

            ktl::Awaitable<ktl::StatusCode> CreateLogFileAsync(
                bool createNew,
                ktl::CancellationToken const & cancellationToken,
                Data::Log::ILogicalLog::SPtr & result) override;

        private:

            static ktl::StatusCode StringToGuid(
                std::wstring const & string,
                KGuid& guid
                );

            static Common::Guid ToCommonGuid(KGuid & g)
            {
                return Common::Guid(g);
            }

            KLogManager(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders const & runtimeFolders,
                Data::Log::LogManager & appHostLogManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient);

            ktl::Awaitable<void> DeleteLogFileAsync(
                KString const & alias,
                ktl::CancellationToken & cancellationToken);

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
