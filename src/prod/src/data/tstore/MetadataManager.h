// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class MetadataManager 
        {
        public:
           static void AddFile(
              /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& table,
              /* [in] */ std::uint32_t fileId,
              /* [in] */ FileMetadata& metadata);

           static void RemoveFile(
              /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& table,
              /* [in] */ std::uint32_t fileId);

           static ktl::Awaitable<void> OpenAsync(
              /* [in] */ MetadataTable& metadataTable,
              /* [in] */ ktl::io::KStream& stream,
              /* [in] */ std::uint64_t length,
              /* [in] */ KAllocator& allocator,
              /* [in] */ StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> OpenAsync(
              /* [in] */ MetadataTable& metdataTable,
              /* [in] */ KString const & fileName,
              /* [in] */ KAllocator& allocator,
              /* [in] */ StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> PopulateMetadataAsync(
              /* [in] */ MetadataTable& metadataTable,
              /* [in] */ ktl::io::KStream& stream,
              /* [in] */ std::uint64_t length,
              /* [in] */ KAllocator& allocator,
              /* [in] */ StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> PopulateMetadataAsync(
              /* [in] */ MetadataTable& metadataTable,
              /* [in] */ KString const & fileName,
              /* [in] */ KAllocator& allocator,
              /* [in] */ StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> MetadataManager::WriteAsync(
              /* [in] */ MetadataTable& metadataTable,
              /* [in] */ ktl::io::KStream& stream,
              /* [in] */ KAllocator& allocator);

           static ktl::Awaitable<void> MetadataManager::WriteAsync(
               /* [in] */ MetadataTable& metadataTable,
               /* [in] */ KString const & fileName,
               /* [in] */ KAllocator& allocator);

           static ktl::Awaitable<void> MetadataManager::SafeFileReplaceAsync(
               /* [in] */ KString const & checkpointFileName,
               /* [in] */ KString const & temporaryCheckpointFileName,
               /* [in] */ KString const & backupCheckpointFileName,
               /* [in] */ bool isValueAReferenceType,
               /* [in] */ StoreTraceComponent & traceComponent,
               /* [in] */ KAllocator & allocator);

           static ktl::Awaitable<void> ValidateAsync(
               /* [in] */ KString const& filename,
               /* [in] */ KAllocator& allocator);

            template<typename TValue>
            static ktl::Awaitable<TValue> ReadValueAsync(
                /* [in] */ FileMetadata& fileMetadata,
                /* [in] */ VersionedItem<TValue>& item,
                /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueSerializer)
            {
                ASSERT_IF(fileMetadata.CheckpointFileSPtr == nullptr, "Checkpoint file with id '{0}' does not exist in memory.", item.GetFileId());
                
                return fileMetadata.CheckpointFileSPtr->ReadValueAsync<TValue>(item, valueSerializer);
            }

            template<typename TValue>
            static ktl::Awaitable<TValue> ReadValueAsync(
                /* [in] */ MetadataTable& metadataTable,
                /* [in] */ VersionedItem<TValue>& item,
                /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueSerializer)
            {
                auto fileId = item.GetFileId();
                FileMetadata::SPtr fileMetadataSPtr = nullptr;
                bool result = metadataTable.Table->TryGetValue(fileId, fileMetadataSPtr);
                if (!result)
                {
                    throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
                }

                ASSERT_IFNOT(fileMetadataSPtr->CheckpointFileSPtr != nullptr, "Checkpoint file with id '{0}' does not exist in memory.", fileId);

                return MetadataManager::ReadValueAsync<TValue>(*fileMetadataSPtr, item, valueSerializer);
            }

            template<typename TValue>
            static ktl::Awaitable<KBuffer::SPtr> ReadValueAsync(
                /* [in] */ MetadataTable& metadataTable,
                /* [in] */ VersionedItem<TValue>& item)
            {
                auto fileId = item.GetFileId();
                FileMetadata::SPtr fileMetadataSPtr = nullptr;
                bool result = metadataTable.Table->TryGetValue(fileId, fileMetadataSPtr);
                if (!result)
                {
                    throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
                }

                ASSERT_IFNOT(fileMetadataSPtr->CheckpointFileSPtr != nullptr, "Checkpoint file with id '{0}' does not exist in memory.", fileId);
                
                return fileMetadataSPtr->CheckpointFileSPtr->ReadValueAsync(item);
            }

        private:
           static const std::uint32_t FileVersion = 1;
           static const std::uint32_t MemoryBufferFlushSize = 32 * 1024;

           static ktl::Awaitable<std::uint32_t> ReadDiskMetadataAsync(
               /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& metadataTable,
               /* [in] */ ktl::io::KStream& stream,
               /* [in] */ MetadataManagerFileProperties& properties,
               /* [in] */ KAllocator& allocator,
               /* [in] */ StoreTraceComponent & traceComponent);

            static ktl::Awaitable<MetadataManagerFileProperties::SPtr> MetadataManager::WriteDiskMetadataAsync(
               /* [in] */ IDictionary<std::uint32_t, FileMetadata::SPtr>& metadataTable,
               /* [in] */ ktl::io::KStream& outputStream,
               /* [in] */ KAllocator& allocator);

           static ktl::Awaitable<void>FlushMemoryBufferAsync(
              /* [in] */ ktl::io::KStream& fileStream,
              /* [in] */ SharedBinaryWriter& binaryWriter);

        };
    }
}
