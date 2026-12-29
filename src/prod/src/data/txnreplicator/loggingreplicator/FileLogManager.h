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
        // Used mainly during testing
        // File logical log implementation. Does NOT guarantee atomic writes like the KTL based logical log
        // As a result, if there are crashes, it is possible we run into asserts on recovery
        //
        class FileLogManager final 
            : public LogManager
        {
            K_FORCE_SHARED(FileLogManager)

        public:
        
            static KString::SPtr GetFullPathToLog(
                KString const & folder,
                KString const & fileName,
                KAllocator & allocator);

            static FileLogManager::SPtr Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> CreateCopyLogAsync(
                TxnReplicator::Epoch const startingEpoch,
                std::int64_t startingLsn,
                LogRecordLib::IndexingLogRecord::SPtr & newHead) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() override;

            ktl::Awaitable<ktl::StatusCode> RenameCopyLogAtomicallyAsync() override;

        protected:

            ktl::Awaitable<ktl::StatusCode> CreateLogFileAsync(
                bool createNew,
                ktl::CancellationToken const & cancellationToken,
                Data::Log::ILogicalLog::SPtr & result) override;

        private:
        
            static wchar_t const * const logFileNameSuffix_;
            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

            FileLogManager(
                Data::Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            void DeleteLogFileAsync(KString const & fileName);
        };
    }
}
