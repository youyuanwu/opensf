// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        /// <summary>
        /// Class used to analyze an input backup folder.
        /// Three core responsibilities
        /// - Scan the folder to find all backup and create a backup chain
        /// - Trim the chain so that it only contains the longest chain.
        /// - Verify whether or not the input folder is restore-able.
        /// </summary>
        class BackupFolderInfo final
            : public KObject<BackupFolderInfo>
            , public KShared<BackupFolderInfo>
            , public TxnReplicator::IBackupFolderInfo
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(BackupFolderInfo);
            K_SHARED_INTERFACE_IMP(IBackupFolderInfo);

        public:
            static SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                KGuid const & id,
                KString const & backupFolder,
                KAllocator & allocator,
                bool test_doNotVerifyLogFile = false);

        public:
            __declspec(property(get = get_HighestBackedupEpoch)) TxnReplicator::Epoch HighestBackedupEpoch;
            TxnReplicator::Epoch get_HighestBackedupEpoch() const;

            __declspec(property(get = get_HighestBackedupLSN)) FABRIC_SEQUENCE_NUMBER HighestBackedupLSN;
            FABRIC_SEQUENCE_NUMBER get_HighestBackedupLSN() const;

            __declspec(property(get = get_BackupMetadataArray)) KArray<BackupMetadataFile::CSPtr> const & BackupMetadataArray;
            KArray<BackupMetadataFile::CSPtr> const & get_BackupMetadataArray() const;

            __declspec(property(get = get_StateManagerBackupFolderPath)) KString::CSPtr StateManagerBackupFolderPath;
            KString::CSPtr get_StateManagerBackupFolderPath() const;

            __declspec(property(get = get_LogPathList)) KArray<KString::CSPtr> const & LogPathList;
            KArray<KString::CSPtr> const & get_LogPathList() const override;

            __declspec(property(get = get_FullBackupFolderPath)) KString::SPtr FullBackupFolderPath;
            KString::SPtr get_FullBackupFolderPath() const;

        public:
            ktl::Awaitable<void> AnalyzeAsync(
                ktl::CancellationToken const & cancellationToken);

        private:
            BackupFolderInfo(
                Utilities::PartitionedReplicaId const & traceId,
                KGuid const & id,
                KString const & backupFolder,
                bool test_doNotVerifyLogFile);

        private:
            ktl::Awaitable<void> AddFolderAsync(
                FABRIC_BACKUP_OPTION backupOption,
                std::wstring const & backupDirectoryPath,
                std::wstring const & backupMetadataFilePath,
                ktl::CancellationToken const & cancellationToken);

            void Trim();

            ktl::Awaitable<void> VerifyAsync(
                ktl::CancellationToken const & cancellationToken);

            void VerifyMetadataList();

            ktl::Awaitable<void> VerifyLogFilesAsync(
                ktl::CancellationToken const & cancellationToken);

        private:
            void TraceException(
                Common::WStringLiteral const & message,
                ktl::Exception & exception) const;

            void ThrowIfNecessary(
                ktl::StatusCode status,
                std::wstring const & message) const;

        private:
            KGuid const id_;
            KString::CSPtr const backupFolderCSPtr_;

        private:
            KArray<TxnReplicator::BackupVersion> backupVersionArray_;
            KArray<BackupMetadataFile::CSPtr> metadataArray_;
            KArray<KString::CSPtr> logFilePathArray_;
        
        private:
            KString::SPtr fullBackupFolderPath_;
            KString::CSPtr stateManagerBackupFolderPath_;

            /// <summary>
            /// Test only flag - DO NOT USE IN PRODUCTION
            /// Normally as part of verification, each log file is opened to verify that they have valid footers (at least).
            /// With this setting, this verification is by passed.
            /// </summary>
            bool const test_doNotVerifyLogFile_;
        };
    }
}
