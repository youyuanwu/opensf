// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        //
        // An abstraction for an iterator over log records that are created from a valid physical log reader
        //
        class LogRecords
            : public Utilities::IAsyncEnumerator<LogRecord::SPtr>
            , public KObject<LogRecords>
            , public KShared<LogRecords>
        {

            K_FORCE_SHARED(LogRecords)
            K_SHARED_INTERFACE_IMP(IDisposable)
            K_SHARED_INTERFACE_IMP(IAsyncEnumerator)

        public:

            static Utilities::IAsyncEnumerator<LogRecord::SPtr>::SPtr Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ILogManagerReadOnly & logManager,
                /* [in] */ std::uint64_t enumerationStartingPosition,
                /* [in] */ std::uint64_t enumerationEndingPosition,
                /* [in] */ std::int64_t enumerationStartedAtLsn,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType,
                /* [in] */ std::int64_t readAheadCacheSize,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

            static LogRecords::SPtr Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLogReadStream & readStream,
                /* [in] */ InvalidLogRecords & invalidLogRecords,
                /* [in] */ std::uint64_t enumerationStartingPosition,
                /* [in] */ std::uint64_t enumerationEndingPosition,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_LastPhysicalRecord)) PhysicalLogRecord::SPtr LastPhysicalRecord;
            PhysicalLogRecord::SPtr get_LastPhysicalRecord() const
            {
                return lastPhysicalRecord_;
            }

            LogRecord::SPtr GetCurrent() override
            {
                return currentRecord_;
            }

            void Dispose();

            ktl::Awaitable<bool> MoveNextAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            void Reset() override;

        private:

            LogRecords(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ILogManagerReadOnly & logManager,
                /* [in] */ std::uint64_t enumerationStartingPosition,
                /* [in] */ std::uint64_t enumerationEndingPosition,
                /* [in] */ std::int64_t enumerationStartedAtLsn,
                /* [in] */ std::int64_t readAheadCacheSize,
                /* [in] */ KStringView const & readerName,
                /* [in] */ LogReaderType::Enum readerType,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            LogRecords(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLogReadStream & readStream,
                /* [in] */ InvalidLogRecords & invalidLogRecords,
                /* [in] */ std::uint64_t enumerationStartingPosition,
                /* [in] */ std::uint64_t enumerationEndingPosition,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            ktl::Task DisposeReadStream();

            bool isDisposed_;
            ILogManagerReadOnly::SPtr const logManager_;
            std::uint64_t const enumerationEndingPosition_;
            KLocalString<Constants::LogReaderNameMaxLength> readerName_;
            LogReaderType::Enum const readerType_;
            Data::Log::ILogicalLogReadStream::SPtr const readStream_;
            
            std::uint64_t enumerationStartingPosition_;
            std::int64_t enumerationStartAtLsn_;
            LogRecord::SPtr currentRecord_;
            PhysicalLogRecord::SPtr lastPhysicalRecord_;

            InvalidLogRecords::SPtr invalidLogRecords_;
            TxnReplicator::IOMonitor::SPtr ioMonitor_;
        };
    }
}
