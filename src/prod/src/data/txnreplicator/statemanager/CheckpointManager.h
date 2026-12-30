// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <shared_mutex>

#include <optional>
#include <vector>

namespace Data
{
    namespace StateManager
    {
        //
        // This component is in charge SM (local) checkpointing.
        //
        class CheckpointManager final :
            public KObject<CheckpointManager>,
            public KShared<CheckpointManager>,
            public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(CheckpointManager)

        public:
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ ApiDispatcher & apiDispatcher,
                /* [in] */ KStringView const & workFolderPath,
                /* [in] */ KStringView const & replicaFolderPath,
                /* [in] */ SerializationMode::Enum serializationMode,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

        public: // Properties
            __declspec(property(get = get_PrepareCheckpointLSN)) FABRIC_SEQUENCE_NUMBER PrepareCheckpointLSN;
            FABRIC_SEQUENCE_NUMBER get_PrepareCheckpointLSN() const;

        public: // Checkpoint APIs.
            void PrepareCheckpoint(
                /* [in] */ MetadataManager const & metadataManager,
                /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN);

            ktl::Awaitable<void> PerformCheckpointAsync(
                /* [in] */ MetadataManager const & metadataManager,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in] */ bool hasPersistedState = true);

            ktl::Awaitable<void> CompleteCheckpointAsync(
                /* [in] */ MetadataManager const & metadataManager,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            // Disengaged only when recovery created the initial checkpoint.
            using RecoveredMetadata = std::optional<std::vector<Metadata::SPtr>>;
            ktl::Awaitable<void> RecoverCheckpointAsync(
                /* [in] */ MetadataManager & metadataManager,
                /* [out] */ RecoveredMetadata & recoveredMetadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            TxnReplicator::OperationDataStream::SPtr GetCurrentState(
                /* [in] */ FABRIC_REPLICA_ID targetReplicaId);

            void RemoveStateProvider(/* [in] */ std::int64_t stateProviderId);

        public:// Backup and Restore APIs.
            ktl::Awaitable<void> BackupCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> RestoreCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> BackupActiveStateProviders(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

        public: // Read APIs.
            std::vector<Metadata::CSPtr> GetPreparedActiveOrDeletedList(
                /* [in] */ MetadataMode::Enum filterMode);

            std::vector<Metadata::CSPtr> GetCopyOrCheckpointActiveList();

        public:
            void Clean();

        private:
            ktl::Awaitable<void> CloseEnumeratorAndThrowIfOnFailureAsync(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ CheckpointFileAsyncEnumerator & enumerator);

            KString::CSPtr GetCheckpointFilePath(/* [in] */ KStringView const & fileName);
            std::vector<Metadata::CSPtr> GetOrderedMetadataArray();

            // Summary: Moves files in managed path into native path.
            [[nodiscard]] ktl::StatusCode MoveManagedFileIfNecessary(
                /* [in] */ KStringView const & fileName) noexcept;

            void PopulateSnapshotAndMetadataCollection(
                /* [in][out] */ std::vector<SerializableMetadata::CSPtr> & metadataArray,
                /* [in] */ MetadataMode::Enum filterMode);

        private:
            FAILABLE CheckpointManager(
                /* [in] */ Utilities::PartitionedReplicaId const & partitionedReplicId,
                /* [in] */ ApiDispatcher & apiDispatcher,
                /* [in] */ KStringView const & workFolderPath,
                /* [in] */ KStringView const & replicaFolderPath,
                /* [in] */ SerializationMode::Enum serializationMode);

        private: // Constants
            KStringView const CurrentCheckpointPrefix = L"StateManager.cpt";
            KStringView const TempCheckpointPrefix = L"StateManager.tmp";
            KStringView const BackupCheckpointPrefix = L"StateManager.bkp";

            // CRC64 of "StateManager"
            std::wstring const ManagedCurrentCheckpointSuffix = L"C8FE46D09D0660D7";

            // CRC64 of "StateManager_tmp"
            std::wstring const ManagedTmpCheckpointSuffix = L"33016AD7CC038B6F";

            // CRC64 of "StateManager_bkp"
            std::wstring const ManagedBackupCheckpointSuffix = L"AB9A0E2FFBE60B9";

        private: // Initialize in the constructor.
            SerializationMode::Enum const serializationMode_;

            FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;

        private: // Initialized in constructor initialization list.
            const ApiDispatcher::SPtr apiDispatcherSPtr_;

            // Lock used to protect copyOrCheckpointMetadataSnapshot_.
            std::shared_mutex checkpointStateLock_;

            // Separate snapshots let us reserve the exact number of entries before serialization.
            std::unordered_map<std::int64_t, Metadata::CSPtr> prepareCheckpointActiveMetadataSnapshot_;
            std::unordered_map<std::int64_t, Metadata::CSPtr> prepareCheckpointDeletedMetadataSnapshot_;

            // Table of state providers that should be copied as part of the copy.
            std::unordered_map<std::int64_t, Metadata::CSPtr> copyOrCheckpointMetadataSnapshot_;

        private:
            KString::CSPtr workFolder_;
            KString::CSPtr tempCheckpointFilePath_;
            KString::CSPtr currentCheckpointFilePath_;
            KString::CSPtr backupCheckpointFilePath_;
        };
    }
}
