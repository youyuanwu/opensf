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
                Utilities::PartitionedReplicaId const & traceId,
                KWString const & filePath,
                KAllocator & allocator,
                SPtr & result) noexcept;

            static ktl::Awaitable<void> SafeFileReplaceAsync(
                Data::Utilities::PartitionedReplicaId const & partitionedReplicaId,
                KString const & checkpointFileName,
                KString const & temporaryCheckpointFileName,
                KString const & backupCheckpointFileName,
                ktl::CancellationToken const & cancellationToken,
                KAllocator & allocator);

            static OperationDataEnumerator::SPtr GetCopyData(
                Data::Utilities::PartitionedReplicaId const & traceId,
                std::span<SerializableMetadata::CSPtr const> stateArray,
                FABRIC_REPLICA_ID targetReplicaId,
                SerializationMode::Enum serailizationMode,
                KAllocator & allocator);

            static KSharedPtr<SerializableMetadataEnumerator> ReadCopyData(
                Data::Utilities::PartitionedReplicaId const & traceId,
                Data::Utilities::OperationData const * const operationData,
                KAllocator & allocator);

        public:
            __declspec(property(get = get_FileSize)) std::int64_t FileSize;
            std::int64_t get_FileSize() const;

            __declspec(property(get = get_PropertiesSPtr)) CheckpointFileProperties::SPtr PropertiesSPtr;
            CheckpointFileProperties::SPtr get_PropertiesSPtr() { return propertiesSPtr_; }

        public:
            // Create a new CheckpointFile and write it to the given file.    
            ktl::Awaitable<void> WriteAsync(
                std::span<SerializableMetadata::CSPtr const> metadataArray,
                SerializationMode::Enum serailizationMode,
                bool allowPrepareCheckpointLSNToBeInvalid,
                FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN,
                ktl::CancellationToken const & cancellationToken);

            // Open a existing CheckpointFile
            ktl::Awaitable<void> ReadAsync(
                ktl::CancellationToken const & cancellationToken);

        public:
            CheckpointFileAsyncEnumerator::SPtr GetAsyncEnumerator() const;

        private:
            ktl::Awaitable<void> WriteMetadataAsync(
                std::span<SerializableMetadata::CSPtr const> metadataArray,
                SerializationMode::Enum serailizationMode,
                bool allowPrepareCheckpointLSNToBeInvalid,
                FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN,
                ktl::CancellationToken const & cancellationToken,
                ktl::io::KStream & fileStream);

            ktl::Awaitable<Utilities::BlockHandle::SPtr> WritePropertiesAsync(
                ktl::CancellationToken const & cancellationToken,
                ktl::io::KFileStream & fileStream);

            ktl::Awaitable<void> WriteFooterAsync(
                ktl::CancellationToken const & cancellationToken,
                ktl::io::KFileStream & fileStream,
                Data::Utilities::BlockHandle & propertiesBlockHandle);

            ktl::Awaitable<void> ReadPropertiesAsync(
                ktl::io::KFileStream & fileStream,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> ReadFooterAsync(
                ktl::io::KFileStream & fileStream,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<CheckpointFileBlocks::SPtr> ReadBlocksAsync(
                ktl::io::KStream & stream,
                ktl::CancellationToken const & cancellationToken);

        private:
            static std::uint32_t WriteMetadata(
                Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryWriter & writer,
                SerializableMetadata const & metadata,
                SerializationMode::Enum serailizationMode);

            static void WriteManagedInitializationParameter(
                Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryWriter & writer,
                Utilities::OperationData const * const initializationParameter);

            static void WriteNativeInitializationParameter(
                Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryWriter & writer,
                Utilities::OperationData const * const initializationParameter);

        private: // Constructor
            CheckpointFile(
                Utilities::PartitionedReplicaId const & traceId,
                KWString const & filePath) noexcept;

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
