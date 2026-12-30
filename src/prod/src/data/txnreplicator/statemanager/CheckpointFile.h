// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <span>

namespace Data
{
    namespace StateManager
    {
        // StateManager checkpoint file format.
        //
        //  Here is what the file looks like:
        //         
        //              |__Metadata_1__|__Checksum__|
        //              |__Metadata_2__|__Checksum__|
        //                         ......                   
        //              |__Metadata_N__|__Checksum__|
        //              |__FileBlock___|__Checksum__|
        //              |__Properties__|__Checksum__|
        //              |__Footer______|__Checksum__|
        //  
        //  Metadata section shows stateprovider information
        //  FileBlock contains the information 1. how many metadatas 2. size of each metadata
        //  Properties is key-value pairs of checkpoint file properties
        //  Footer section has the version, properties offset and size
        //  Checksum used to check whether the data is corrupted or not
        //
        class CheckpointFile
            : public KObject<CheckpointFile>
            , public KShared<CheckpointFile>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(CheckpointFile)
            
            // Use friend class to test the private function ReadMetadata and WriteMetadata
            friend class TestCheckpointFileReadWrite;
            friend class SerializableMetadataEnumerator;

        public:
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KWString const & filePath,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

            static ktl::Awaitable<void> SafeFileReplaceAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & partitionedReplicaId,
                /* [in] */ KString const & checkpointFileName,
                /* [in] */ KString const & temporaryCheckpointFileName,
                /* [in] */ KString const & backupCheckpointFileName,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in] */ KAllocator & allocator);

            static OperationDataEnumerator::SPtr GetCopyData(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::span<SerializableMetadata::CSPtr const> stateArray,
                /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ KAllocator & allocator);

            static KSharedPtr<SerializableMetadataEnumerator> ReadCopyData(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in][optional] */ Data::Utilities::OperationData const * const operationData,
                /* [in] */ KAllocator & allocator);

        public:
            __declspec(property(get = get_FileSize)) std::int64_t FileSize;
            std::int64_t get_FileSize() const;

            __declspec(property(get = get_PropertiesSPtr)) CheckpointFileProperties::SPtr PropertiesSPtr;
            CheckpointFileProperties::SPtr get_PropertiesSPtr() { return propertiesSPtr_; }

        public:
            // Create a new CheckpointFile and write it to the given file.    
            ktl::Awaitable<void> WriteAsync(
                /* [in] */ std::span<SerializableMetadata::CSPtr const> metadataArray,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ bool allowPrepareCheckpointLSNToBeInvalid,
                /* [in] */ FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            // Open a existing CheckpointFile
            ktl::Awaitable<void> ReadAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken);

        public:
            CheckpointFileAsyncEnumerator::SPtr GetAsyncEnumerator() const;

        private:
            ktl::Awaitable<void> WriteMetadataAsync(
                std::span<SerializableMetadata::CSPtr const> metadataArray,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ bool allowPrepareCheckpointLSNToBeInvalid,
                /* [in] */ FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][out] */ ktl::io::KStream & fileStream);

            ktl::Awaitable<Utilities::BlockHandle::SPtr> WritePropertiesAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][out] */ ktl::io::KFileStream & fileStream);

            ktl::Awaitable<void> WriteFooterAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ Data::Utilities::BlockHandle & propertiesBlockHandle);

            ktl::Awaitable<void> ReadPropertiesAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> ReadFooterAsync(
                /* [in] */ ktl::io::KFileStream & fileStream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<CheckpointFileBlocks::SPtr> ReadBlocksAsync(
                /* [in] */ ktl::io::KStream & stream,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

        private:
            static std::uint32_t WriteMetadata(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Utilities::BinaryWriter & writer,
                /* [in] */ SerializableMetadata const & metadata,
                /* [in] */ SerializationMode::Enum serailizationMode);

            static void WriteManagedInitializationParameter(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Utilities::BinaryWriter & writer,
                /* [in] */ Utilities::OperationData const * const initializationParameter);

            static void WriteNativeInitializationParameter(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Utilities::BinaryWriter & writer,
                /* [in] */ Utilities::OperationData const * const initializationParameter);

        private: // Constructor
            CheckpointFile(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KWString const & filePath) noexcept;

        private:
            static const std::uint32_t CopyProtocolVersion;
            static const std::uint32_t DesiredBlockSize;
            static const std::uint32_t Version;
            static const std::int64_t BlockSizeSectionSize;
            static const std::int64_t CheckSumSectionSize;

        private:
            const KWString filePath_;

        private:
            CheckpointFileBlocks::SPtr blocks_;

            // propertiesSPtr is the file properties
            CheckpointFileProperties::SPtr propertiesSPtr_;

            // footerSPtr has the information about version and offset and size of properties
            Utilities::FileFooter::SPtr footerSPtr_;

            std::int64_t fileSize_;
            std::uint32_t rootStateProviderCount_;
            std::uint32_t stateProviderCount_;
        };
    }
}
