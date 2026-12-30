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
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> CreateCopyLogAsync(
                /* [in] */ TxnReplicator::Epoch const startingEpoch,
                /* [in] */ std::int64_t startingLsn,
                /* [out] */ LogRecordLib::IndexingLogRecord::SPtr & newHead) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() override;

            ktl::Awaitable<ktl::StatusCode> RenameCopyLogAtomicallyAsync() override;

        protected:

            ktl::Awaitable<ktl::StatusCode> CreateLogFileAsync(
                /* [in] */ bool createNew,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Data::Log::ILogicalLog::SPtr & result) override;

        private:
        
            static wchar_t const * const logFileNameSuffix_;
            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

            FileLogManager(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            void DeleteLogFileAsync(KString const & fileName);
        };
    }
}
