// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //  Here is what the file looks like:
        //         
        //              |__Properties__|__Checksum__|
        //              |__Footer______|__Checksum__|
        //  
        //  Properties is key-value pairs of BackupMetadataFile properties
        //  Footer section has the version, properties offset and size
        //  Checksum used to check whether the data is corrupted or not
        //
        class BackupMetadataFile final
            : public KObject<BackupMetadataFile>
            , public KShared<BackupMetadataFile>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(BackupMetadataFile)

        public: // Static functions.
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KWString const & filePath,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

        public: // Properties.
            __declspec(property(get = get_FileName)) KWString const FileName;
            KWString const get_FileName() const;

            __declspec(property(get = get_BackupEpoch)) TxnReplicator::Epoch BackupEpoch;
            TxnReplicator::Epoch get_BackupEpoch() const;

            __declspec(property(get = get_BackupId)) KGuid BackupId;
            KGuid get_BackupId() const;

            __declspec(property(get = get_BackupLSN)) FABRIC_SEQUENCE_NUMBER BackupLSN;
            FABRIC_SEQUENCE_NUMBER get_BackupLSN() const;

            __declspec(property(get = get_BackupOption)) FABRIC_BACKUP_OPTION BackupOption;
            FABRIC_BACKUP_OPTION get_BackupOption() const;

            __declspec(property(get = get_ParentBackupId)) KGuid ParentBackupId;
            KGuid get_ParentBackupId() const;

            __declspec(property(get = get_PropertiesPartitionId)) KGuid PropertiesPartitionId;
            KGuid get_PropertiesPartitionId() const;

            __declspec(property(get = get_PropertiesReplicaId)) FABRIC_REPLICA_ID PropertiesReplicaId;
            FABRIC_REPLICA_ID get_PropertiesReplicaId() const;

            __declspec(property(get = get_StartingEpoch)) TxnReplicator::Epoch StartingEpoch;
            TxnReplicator::Epoch get_StartingEpoch() const;

            __declspec(property(get = get_StartingLSN)) FABRIC_SEQUENCE_NUMBER StartingLSN;
            FABRIC_SEQUENCE_NUMBER get_StartingLSN() const;

        public:
            // Create a new BackupMetadataFile and write it to the given file.    
            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ KGuid const & parentBackupId,
                /* [in] */ KGuid const & backupId,
                /* [in] */ KGuid const & partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ TxnReplicator::Epoch const & startingEpoch,
                /* [in] */ FABRIC_SEQUENCE_NUMBER startingLSN,
                /* [in] */ TxnReplicator::Epoch const & backupEpoch,
                /* [in] */ FABRIC_SEQUENCE_NUMBER backupLSN,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            // Open a existing BackupMetadataFile
            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                /* [in] */ KGuid const & readId,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        public:
            bool Equals(/* [in] */ BackupMetadataFile const & other) const noexcept;

        private:
            ktl::Awaitable<ktl::StatusCode> ReadFooterAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReadPropertiesAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        private: // Constructor
            BackupMetadataFile::BackupMetadataFile(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KWString const & filePath,
                /* [in] */ BackupMetadataFileProperties & properties) noexcept;

        private:
            static const std::uint32_t Version = 1;
            static const std::int64_t CheckSumSectionSize = sizeof(std::uint64_t);

        private: // Initializer list initialized.
            KWString filePath_;

        private: // Set later.
                 // propertiesSPtr is the file properties
            BackupMetadataFileProperties::SPtr propertiesSPtr_;

            // footerSPtr has the information about version and offset and size of properties
            Utilities::FileFooter::SPtr footerSPtr_;
        };
    }
}
