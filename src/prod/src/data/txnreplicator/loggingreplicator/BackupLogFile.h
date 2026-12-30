// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class BackupLogFile final
            : public KObject<BackupLogFile>
            , public KShared<BackupLogFile>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(BackupLogFile)

        public: // Static functions.
            static SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const& traceId,
                /* [in] */ KWString const & filePath,
                /* [in] */ KAllocator & allocator);

        public: // Properties
            __declspec(property(get = get_FileName)) KWString const FileName;
            KWString const BackupLogFile::get_FileName() const;

            __declspec(property(get = get_Size)) std::int64_t Size;
            std::int64_t BackupLogFile::get_Size() const;

            __declspec(property(get = get_SizeInKB)) std::uint32_t SizeInKB;
            std::uint32_t BackupLogFile::get_SizeInKB() const;

            __declspec(property(get = get_WriteTimeInMilliseconds)) std::int64_t WriteTimeInMilliseconds;
            std::int64_t BackupLogFile::get_WriteTimeInMilliseconds() const;

            __declspec(property(get = get_Count)) std::uint32_t Count;
            std::uint32_t BackupLogFile::get_Count() const;

            __declspec(property(get = get_IndexingRecordEpoch)) TxnReplicator::Epoch IndexingRecordEpoch;
            TxnReplicator::Epoch BackupLogFile::get_IndexingRecordEpoch() const;

            __declspec(property(get = get_IndexingRecordLSN)) FABRIC_SEQUENCE_NUMBER IndexingRecordLSN;
            FABRIC_SEQUENCE_NUMBER BackupLogFile::get_IndexingRecordLSN() const;

            __declspec(property(get = get_LastBackedUpEpoch)) TxnReplicator::Epoch LastBackedUpEpoch;
            TxnReplicator::Epoch BackupLogFile::get_LastBackedUpEpoch() const;

            __declspec(property(get = get_LastBackedUpLSN)) FABRIC_SEQUENCE_NUMBER LastBackedUpLSN;
            FABRIC_SEQUENCE_NUMBER BackupLogFile::get_LastBackedUpLSN() const;

        public: 
            // Create a new CheckpointFile and write it to the given file.    
            ktl::Awaitable<void> WriteAsync(
                /* [in] */ Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr> & logRecords,
                /* [in] */ LogRecordLib::BackupLogRecord const & backupLogRecord,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            // Open a existing CheckpointFile
            ktl::Awaitable<void> ReadAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken);

        public:
            BackupLogFileAsyncEnumerator::SPtr GetAsyncEnumerator() const;

            ktl::Awaitable<void> VerifyAsync();

        private: // Constructor
            BackupLogFile::BackupLogFile(
                /* [in] */ Utilities::PartitionedReplicaId const& traceId,
                /* [in] */ KWString const & filePath) noexcept;

        private: // Private functions
            ktl::Awaitable<void> WriteLogRecordsAsync(
                /* [in] */ Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr> & logRecords,
                /* [in] */ ktl::CancellationToken const& cancellationToken,
                /* [in][out] */ ktl::io::KStream & outputStream);

            ktl::Awaitable<void> WriteLogRecordsAsync(
                /* [in] */ IncrementalBackupLogRecordsAsyncEnumerator & logRecords,
                /* [in] */ ktl::CancellationToken const& cancellationToken,
                /* [in][out] */ ktl::io::KStream & outputStream);

            ktl::Awaitable<void> WriteLogRecordBlockAsync(
                /* [in] */ ktl::CancellationToken const& cancellationToken,
                /* [in] */ std::uint32_t blockSize,
                /* [in][out] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ KArray<Utilities::OperationData::CSPtr> & operationDataArray,
                /* [in][out] */ ktl::io::KStream & outputStream);

            ktl::Awaitable<void> WriteFooterAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ Data::Utilities::BlockHandle & propertiesBlockHandle,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> ReadFooterAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<Utilities::BlockHandle::SPtr> WritePropertiesAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> ReadPropertiesAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

        private: // Constants.
            static const std::uint32_t NumberOfBytesInKB = 1024;
            static const std::uint32_t InitialSizeOfMemoryStream = 32 * NumberOfBytesInKB;
            static const std::uint32_t MinimumIntermediateFlushSize = InitialSizeOfMemoryStream;
            static const std::uint32_t Version = 1;
            static const std::uint8_t BlockSizeSectionSize = sizeof(std::uint32_t);
            static const std::uint8_t CheckSumSectionSize = sizeof(std::uint64_t);

        private: // Initializer list initialized.
            KWString filePath_;

        private: // Default initialized
            std::int64_t size_ = 0;
            std::int64_t writeTimeInMilliseconds_ = 0;

        private: // Set later.
            // propertiesSPtr is the file properties
            BackupLogFileProperties::SPtr propertiesSPtr_;

            // footerSPtr has the infomation about version and offset and size of properties
            Utilities::FileFooter::SPtr footerSPtr_;
        };
    }
}
