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
              IDictionary<std::uint32_t, FileMetadata::SPtr>& table,
              std::uint32_t fileId,
              FileMetadata& metadata);

           static void RemoveFile(
              IDictionary<std::uint32_t, FileMetadata::SPtr>& table,
              std::uint32_t fileId);

           static ktl::Awaitable<void> OpenAsync(
              MetadataTable& metadataTable,
              ktl::io::KStream& stream,
              std::uint64_t length,
              KAllocator& allocator,
              StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> OpenAsync(
              MetadataTable& metdataTable,
              KString const & fileName,
              KAllocator& allocator,
              StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> PopulateMetadataAsync(
              MetadataTable& metadataTable,
              ktl::io::KStream& stream,
              std::uint64_t length,
              KAllocator& allocator,
              StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> PopulateMetadataAsync(
              MetadataTable& metadataTable,
              KString const & fileName,
              KAllocator& allocator,
              StoreTraceComponent & traceComponent);

           static ktl::Awaitable<void> MetadataManager::WriteAsync(
              MetadataTable& metadataTable,
              ktl::io::KStream& stream,
              KAllocator& allocator);

           static ktl::Awaitable<void> MetadataManager::WriteAsync(
               MetadataTable& metadataTable,
               KString const & fileName,
               KAllocator& allocator);

           static ktl::Awaitable<void> MetadataManager::SafeFileReplaceAsync(
               KString const & checkpointFileName,
               KString const & temporaryCheckpointFileName,
               KString const & backupCheckpointFileName,
               bool isValueAReferenceType,
               StoreTraceComponent & traceComponent,
               KAllocator & allocator);

           static ktl::Awaitable<void> ValidateAsync(
               KString const& filename,
               KAllocator& allocator);

            template<typename TValue>
            static ktl::Awaitable<TValue> ReadValueAsync(
                FileMetadata& fileMetadata,
                VersionedItem<TValue>& item,
                Data::StateManager::IStateSerializer<TValue>& valueSerializer)
            {
                ASSERT_IF(fileMetadata.CheckpointFileSPtr == nullptr, "Checkpoint file with id '{0}' does not exist in memory.", item.GetFileId());
                
                return fileMetadata.CheckpointFileSPtr->ReadValueAsync<TValue>(item, valueSerializer);
            }

            template<typename TValue>
            static ktl::Awaitable<TValue> ReadValueAsync(
                MetadataTable& metadataTable,
                VersionedItem<TValue>& item,
                Data::StateManager::IStateSerializer<TValue>& valueSerializer)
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
                MetadataTable& metadataTable,
                VersionedItem<TValue>& item)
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
               IDictionary<std::uint32_t, FileMetadata::SPtr>& metadataTable,
               ktl::io::KStream& stream,
               MetadataManagerFileProperties& properties,
               KAllocator& allocator,
               StoreTraceComponent & traceComponent);

            static ktl::Awaitable<MetadataManagerFileProperties::SPtr> MetadataManager::WriteDiskMetadataAsync(
               IDictionary<std::uint32_t, FileMetadata::SPtr>& metadataTable,
               ktl::io::KStream& outputStream,
               KAllocator& allocator);

           static ktl::Awaitable<void>FlushMemoryBufferAsync(
              ktl::io::KStream& fileStream,
              SharedBinaryWriter& binaryWriter);

        };
    }
}
